/**
 * @file    i2s_line_test.cpp
 * @brief   Line-test image only: automatic check of every digital audio
 *          line (see i2s_line_test.hpp). Plan:
 *          /mnt/project-files/i2s-linee/3-analisi-piano.md.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 * SPDX-License-Identifier: Apache-2.0
 */

#include "sdkconfig.h"

#if CONFIG_DIGIRADIO_I2S_TEST

#include "i2s_line_test.hpp"

#include "board_pins.hpp"
#include "board_v2.hpp"
#include "chip_temp.hpp"
#include "i2s_journal.hpp"
#include "i2s_line_test_bt.hpp"

#include "core/FrequencyKHz.hpp"
#include "driver/gpio.h"
#include "driver/i2s_std.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "si4684/Si4684Driver.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace i2s_line_test {

namespace {

constexpr char kTag[] = "i2s_lines";

// Criteria (3-analisi-piano.md). The meters floor at about -100 dB.
constexpr float kOnDb = -40.0F;       ///< a known tone is above this
constexpr float kNoiseOnDb = -70.0F;  ///< FM hiss with no antenna
/** A known signal must stand this far above its "off" state, per channel.
 *  Board 1, 22/12: the meters were still falling 0.7 s after a mute, so an
 *  absolute floor gave a false FAIL; a contrast does not depend on it. */
constexpr float kContrastDb = 30.0F;
/** Si4684 wake tone at full amplitude read -4 dB on board 1. */
constexpr float kWakeToneMinDb = -20.0F;
constexpr long kBclkHz = 3072000;
constexpr long kBclkTolHz = 20000;
constexpr long kLrclkHz = 48000;
constexpr long kLrclkTolHz = 1000;

// VU order of cells::kVu.
constexpr int kVuRadioL = 0;
constexpr int kVuRadioR = 1;
constexpr int kVuEspL = 4;
constexpr int kVuEspR = 5;

/** The level detector needs about 600 ms to settle; then 10 reads. */
constexpr int kSettleMs = 1000;
constexpr int kReads = 10;
constexpr int kReadGapMs = 100;
/** Time for the writer task to move to another buffer. */
constexpr int kTxSwitchMs = 30;
/** 100 ms of RX: every sweep frequency is a multiple of 100 Hz, so the
 *  Goertzel bin is exact. */
constexpr std::size_t kSweepFrames = 4800U;
/** Sweep points (4-scansione-frequenze.md). ESP32 and DSP: multiples of
 *  100 Hz so a 480-frame buffer and a 100 ms Goertzel hold whole periods. */
constexpr std::array<int, 9> kSweepHz = {100, 200, 500, 1000, 2000, 5000, 10000, 15000, 20000};
/** Si4684 wake tone: AN649 range 100-2000 Hz. */
constexpr std::array<int, 7> kSiSweepHz = {100, 200, 400, 750, 1000, 1500, 2000};
constexpr std::array<int, 6> kSiSweepAmp = {31, 16, 8, 4, 2, 1};
constexpr int kRefHz = 1000;
/** Allowed gap from the expected level, dB. */
constexpr float kSweepTolDb = 1.0F;
/** Highest frequency held to kSweepTolDb on the outputs; above it, info. */
constexpr int kSweepJudgedMaxHz = 15000;
/** TESTTONE_INCREMENT (export v5, ADDR 37): 0.041667 for 1000 Hz, so
 *  2 * f / fs (deduced, checked on the board by the Goertzel bin). */
constexpr std::uint16_t kCellTestToneIncrement = 37U;
/** Time for a DSP cell change to reach the line output. */
constexpr int kDspSettleMs = 300;
/** Extra delay per read: 10 reads x 100 us cover one 1 kHz period. */
constexpr std::uint32_t kPhaseStepUs = 100U;

constexpr int kSampleRate = 48000;
constexpr int kToneHz = 1000;
/** One buffer is a whole number of tone periods: no click at the seam. */
constexpr int kFrames = 480;
/** DMA of the radio's esp32_i2s_sink (TX, ESP32 -> DSP IN2). */
constexpr std::uint32_t kSinkDmaDesc = 12U;
constexpr std::uint32_t kSinkDmaFrames = 480U;
/** -12 dBFS peak in a 32-bit slot. */
constexpr double kToneAmplitude = 0.25 * 2147483647.0;

/** 98.0 MHz: any free channel gives hiss with no antenna. */
constexpr std::uint32_t kFmKhz = 98000U;
constexpr std::uint16_t kPropAudioMute = 0x0301U;
constexpr std::uint16_t kMuteBoth = 3U;
/** AN649 p.99-101: FM_SOFTMUTE_SNR_ATTENUATION, default 8 dB; 0 = none. */
constexpr std::uint16_t kPropSoftMuteAtten = 0x3501U;
/** AN649 p.81-82: WAKE_TONE enable, period (0 = continuous), amplitude. */
constexpr std::uint16_t kPropWakeToneEnable = 0x0900U;
constexpr std::uint16_t kPropWakeTonePeriod = 0x0901U;
constexpr std::uint16_t kPropWakeToneFreq = 0x0902U;
constexpr std::uint16_t kPropWakeToneAmplitude = 0x0903U;
constexpr std::uint16_t kWakeToneMaxAmplitude = 31U;
// Same crystal values as si4684SelfTest() in the safe image.
constexpr std::uint8_t kXtalIbias = 72U;
constexpr std::uint32_t kXtalHz = 19200000U;

using Vu = adau1452::VuLevels;

[[nodiscard]] bool has(const std::string& s, const char* what)
{
    return s.find(what) != std::string::npos;
}

[[nodiscard]] std::string fmt(const char* f, double a, double b)
{
    char line[96];
    std::snprintf(line, sizeof(line), f, a, b);
    return line;
}

/** The 10 meters after the settle time, each the median of kReads reads
 *  (the readback moves from sample to sample); floor values on error. */
/** Last readVuSettled() reads, kept so a line can print them one by one. */
std::array<Vu, kReads> gLastReads{};

[[nodiscard]] Vu readVuSettled(std::uint32_t phaseStepUs = kPhaseStepUs)
{
    vTaskDelay(pdMS_TO_TICKS(kSettleMs));
    auto& reads = gLastReads;
    for (auto& r : reads) {
        auto vu = board_v2::dsp().readVu();
        r.fill(-200.0F);
        if (vu) {
            r = *vu;
        }
        vTaskDelay(pdMS_TO_TICKS(kReadGapMs));
        // The meter reads one instantaneous sample (Ricerca 2b, S1) and the
        // ESP32 I2S is clocked by the DSP: a 100 ms gap is a whole number of
        // 1 kHz periods, so every read hit the same phase (board 1, 22/12:
        // tone L -30, R -15 dB). Step i * 0.1 ms spreads the 10 reads over
        // one period; the median of a sine is then 3 dB under its peak.
        esp_rom_delay_us(phaseStepUs);
    }
    Vu med{};
    for (std::size_t m = 0; m < med.size(); ++m) {
        std::array<float, kReads> col{};
        for (int i = 0; i < kReads; ++i) {
            col[i] = reads[i][m];
        }
        std::nth_element(col.begin(), col.begin() + kReads / 2, col.end());
        med[m] = col[kReads / 2];
    }
    return med;
}

/** 3V3_AUDIO on for the life of the object, off in every exit path. */
class AnalogCycle {
public:
    AnalogCycle() : on_(board_v2::enableAnalog()) {}
    ~AnalogCycle()
    {
        (void)board_v2::dsp().setMuted(true);
        const auto rst = static_cast<gpio_num_t>(board::pins::Si4684Rstb);
        gpio_set_level(rst, 0);
        board_v2::disableAnalog();
        const auto en = static_cast<gpio_num_t>(board::pins::EnableAnalog);
        gpio_set_level(en, 0);
        gpio_set_direction(en, GPIO_MODE_OUTPUT);
        gpio_set_level(en, 0);
        ESP_LOGW(kTag, "3V3_AUDIO off again");
    }
    AnalogCycle(const AnalogCycle&) = delete;
    AnalogCycle& operator=(const AnalogCycle&) = delete;
    [[nodiscard]] bool on() const noexcept { return on_; }

private:
    bool on_;
};

/** Which channel of the ESP32 TX carries the tone. */
/** 100 ms of interleaved RX, shared by the captures (one at a time). */
std::array<std::int32_t, kSweepFrames * 2> gRx{};

/** Buffers of EspI2sDuplex: tone L, tone R, zeros, sweep sine on L and R. */
enum class ToneSide : int { Left = 0, Right = 1, None = 2, Sweep = 3 };

/**
 * I2S1 slave, TX on GPIO48 and RX on GPIO42, clocks from the ADAU1452 OUT1
 * on GPIO46/47. A task keeps the TX fed with the chosen buffer.
 */
/** How the ESP32 side of lines 1/2 is opened. Duplex: TX and RX on one
 *  controller (I2S1), as until 22/12. Split: TX alone on I2S0 with the DMA
 *  of the radio's esp32_i2s_sink (12 x 480 frames), RX alone on I2S1, as
 *  captureEsp32Tap; both slaves of the same BCLK/LRCLK pins. DuplexI2s0:
 *  the certified audio_shell driver (Director F): TX and RX together on
 *  I2S0, DMA 6 x 240, auto clear. */
enum class I2sWiring : int { Duplex = 0, Split = 1, DuplexI2s0 = 2 };

class EspI2sDuplex {
public:
    explicit EspI2sDuplex(I2sWiring wiring) : wiring_(wiring) { fillBuffers(); }
    ~EspI2sDuplex() { close(); }
    EspI2sDuplex(const EspI2sDuplex&) = delete;
    EspI2sDuplex& operator=(const EspI2sDuplex&) = delete;

    [[nodiscard]] bool open();
    void play(ToneSide side) { side_.store(static_cast<int>(side)); }
    /** Zero crossings per second / 2 on the left channel of 100 ms RX. */
    [[nodiscard]] double captureLeftHz();
    /** Sine of hz (a multiple of 100 Hz, whole periods per buffer) on L and
     *  R at kToneAmplitude, then played. */
    void playSine(int hz);
    /** Goertzel level of hz in 100 ms of RX, dBFS for L and R. */
    [[nodiscard]] std::pair<float, float> captureToneDbfs(int hz);
    [[nodiscard]] unsigned txTimeouts() const { return timeouts_.load(); }
    /** Driver and DMA counters since open(), one line. */
    [[nodiscard]] std::string counters() const;
    /** Last failed write: error code and bytes written; first RX samples. */
    [[nodiscard]] std::string diag() const;
    void close();

private:
    static void writerTask(void* self);
    static bool IRAM_ATTR onSent(i2s_chan_handle_t, i2s_event_data_t*, void* ctx);
    static bool IRAM_ATTR onRecv(i2s_chan_handle_t, i2s_event_data_t*, void* ctx);
    static bool IRAM_ATTR onSendOvf(i2s_chan_handle_t, i2s_event_data_t*, void* ctx);
    static bool IRAM_ATTR onRecvOvf(i2s_chan_handle_t, i2s_event_data_t*, void* ctx);
    void fillBuffers();
    [[nodiscard]] bool openChannels();
    [[nodiscard]] bool initPins(i2s_chan_handle_t ch, int dout, int din);
    void noteWrite(esp_err_t err, std::size_t written);

    I2sWiring wiring_;
    std::atomic<unsigned> sent_{0};
    std::atomic<unsigned> recv_{0};
    std::atomic<unsigned> sendOvf_{0};
    std::atomic<unsigned> recvOvf_{0};
    std::atomic<unsigned> writesOk_{0};
    std::atomic<unsigned> firstTimeoutMs_{0};
    TickType_t openTick_ = 0;

    std::array<std::array<std::int32_t, kFrames * 2>, 4> buf_{};
    i2s_chan_handle_t tx_ = nullptr;
    i2s_chan_handle_t rx_ = nullptr;
    std::atomic<int> side_{static_cast<int>(ToneSide::None)};
    std::atomic<bool> running_{false};
    std::atomic<bool> stopped_{true};
    std::atomic<unsigned> timeouts_{0};
    std::atomic<int> lastErr_{0};
    std::atomic<unsigned> lastWritten_{0};
    std::array<std::int32_t, 4> rxHead_{};
    std::int32_t rxPeak_ = 0;
};

void EspI2sDuplex::fillBuffers()
{
    for (int f = 0; f < kFrames; ++f) {
        const double ph = 2.0 * M_PI * kToneHz * f / kSampleRate;
        const auto v = static_cast<std::int32_t>(kToneAmplitude * std::sin(ph));
        buf_[0][f * 2] = v;      // tone left only
        buf_[1][f * 2 + 1] = v;  // tone right only
    }
}

bool EspI2sDuplex::initPins(i2s_chan_handle_t ch, int dout, int din)
{
    i2s_std_config_t cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(kSampleRate),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT,
                                                        I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = static_cast<gpio_num_t>(board::pins::I2sBclk),
            .ws = static_cast<gpio_num_t>(board::pins::I2sWs),
            .dout = static_cast<gpio_num_t>(dout),
            .din = static_cast<gpio_num_t>(din),
            .invert_flags = {.mclk_inv = false, .bclk_inv = false, .ws_inv = false},
        },
    };
    // Slave mode wants MCLK = 8 x BCLK; APLL gives it (as esp32_i2s_sink).
    cfg.clk_cfg.clk_src = I2S_CLK_SRC_APLL;
    const i2s_event_callbacks_t cbs = {
        .on_recv = &EspI2sDuplex::onRecv,
        .on_recv_q_ovf = &EspI2sDuplex::onRecvOvf,
        .on_sent = &EspI2sDuplex::onSent,
        .on_send_q_ovf = &EspI2sDuplex::onSendOvf,
        .on_tx_sync_evt = nullptr,
    };
    return i2s_channel_init_std_mode(ch, &cfg) == ESP_OK
           && i2s_channel_register_event_callback(ch, &cbs, this) == ESP_OK;
}

bool EspI2sDuplex::openChannels()
{
    if (wiring_ != I2sWiring::Split) {
        const i2s_port_t port = wiring_ == I2sWiring::Duplex ? I2S_NUM_1 : I2S_NUM_0;
        i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(port, I2S_ROLE_SLAVE);
        chan.auto_clear = true;
        return i2s_new_channel(&chan, &tx_, &rx_) == ESP_OK
               && initPins(tx_, board::pins::I2sDout, board::pins::I2sDin)
               && initPins(rx_, board::pins::I2sDout, board::pins::I2sDin);
    }
    i2s_chan_config_t txc = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_SLAVE);
    txc.dma_desc_num = kSinkDmaDesc;
    txc.dma_frame_num = kSinkDmaFrames;
    txc.auto_clear = true;
    i2s_chan_config_t rxc = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_SLAVE);
    return i2s_new_channel(&txc, &tx_, nullptr) == ESP_OK
           && i2s_new_channel(&rxc, nullptr, &rx_) == ESP_OK
           && initPins(tx_, board::pins::I2sDout, I2S_GPIO_UNUSED)
           && initPins(rx_, I2S_GPIO_UNUSED, board::pins::I2sDin);
}

bool EspI2sDuplex::open()
{
    openTick_ = xTaskGetTickCount();
    if (!openChannels() || i2s_channel_enable(tx_) != ESP_OK
        || i2s_channel_enable(rx_) != ESP_OK) {
        close();
        return false;
    }
    running_ = true;
    stopped_ = false;
    if (xTaskCreate(&EspI2sDuplex::writerTask, "i2s_tx", 4096, this, 5, nullptr) != pdPASS) {
        running_ = false;
        stopped_ = true;
        close();
        return false;
    }
    return true;
}

bool EspI2sDuplex::onSent(i2s_chan_handle_t, i2s_event_data_t*, void* ctx)
{
    static_cast<EspI2sDuplex*>(ctx)->sent_.fetch_add(1);
    return false;
}

bool EspI2sDuplex::onRecv(i2s_chan_handle_t, i2s_event_data_t*, void* ctx)
{
    static_cast<EspI2sDuplex*>(ctx)->recv_.fetch_add(1);
    return false;
}

bool EspI2sDuplex::onSendOvf(i2s_chan_handle_t, i2s_event_data_t*, void* ctx)
{
    static_cast<EspI2sDuplex*>(ctx)->sendOvf_.fetch_add(1);
    return false;
}

bool EspI2sDuplex::onRecvOvf(i2s_chan_handle_t, i2s_event_data_t*, void* ctx)
{
    static_cast<EspI2sDuplex*>(ctx)->recvOvf_.fetch_add(1);
    return false;
}

void EspI2sDuplex::noteWrite(esp_err_t err, std::size_t written)
{
    if (err == ESP_OK) {
        writesOk_.fetch_add(1);
        return;
    }
    if (timeouts_.fetch_add(1) == 0) {
        firstTimeoutMs_.store(static_cast<unsigned>(
            pdTICKS_TO_MS(xTaskGetTickCount() - openTick_)));
    }
    lastErr_.store(err);
    lastWritten_.store(static_cast<unsigned>(written));
}

std::string EspI2sDuplex::counters() const
{
    char d[240];
    std::snprintf(d, sizeof(d),
                  "%s: scritture TX riuscite %u, scadute %u (la prima a %u ms "
                  "dall'apertura); interruzioni DMA: TX inviati %u, TX vuoto %u, "
                  "RX ricevuti %u, RX pieno %u\n",
                  wiring_ == I2sWiring::Split    ? "TX su I2S0, RX su I2S1"
                  : wiring_ == I2sWiring::Duplex ? "I2S1 TX+RX insieme"
                                                 : "I2S0 TX+RX insieme",
                  writesOk_.load(), timeouts_.load(), firstTimeoutMs_.load(),
                  sent_.load(), sendOvf_.load(), recv_.load(), recvOvf_.load());
    return d;
}

void EspI2sDuplex::writerTask(void* self)
{
    auto* me = static_cast<EspI2sDuplex*>(self);
    while (me->running_.load()) {
        const auto& b = me->buf_[me->side_.load()];
        std::size_t written = 0;
        const esp_err_t err = i2s_channel_write(me->tx_, b.data(), sizeof(b), &written,
                                                pdMS_TO_TICKS(100));
        me->noteWrite(err, written);
        if (err != ESP_OK) {
            // A write that fails at once must not spin at priority 5: the
            // idle task of this core would starve into the task watchdog.
            vTaskDelay(1);
        }
    }
    me->stopped_ = true;
    vTaskDelete(nullptr);
}

double EspI2sDuplex::captureLeftHz()
{
    auto& rx = gRx;
    std::size_t got = 0;
    // Drop what the DMA ring held from before, then read 100 ms.
    (void)i2s_channel_read(rx_, rx.data(), sizeof(rx), &got, 200);
    got = 0;
    if (i2s_channel_read(rx_, rx.data(), sizeof(rx), &got, 500) != ESP_OK || got < 16) {
        return -1.0;
    }
    const std::size_t frames = got / 8;
    rxPeak_ = 0;
    for (std::size_t f = 0; f < frames; ++f) {
        rxPeak_ = std::max(rxPeak_, rx[f * 2] == INT32_MIN ? INT32_MAX : std::abs(rx[f * 2]));
    }
    for (std::size_t i = 0; i < rxHead_.size() && i < frames; ++i) {
        rxHead_[i] = rx[i * 2];
    }
    unsigned crossings = 0;
    for (std::size_t f = 1; f < frames; ++f) {
        crossings += (rx[f * 2] >= 0) != (rx[(f - 1) * 2] >= 0) ? 1U : 0U;
    }
    return crossings / 2.0 / (static_cast<double>(frames) / kSampleRate);
}

void EspI2sDuplex::playSine(int hz)
{
    play(ToneSide::None);
    vTaskDelay(pdMS_TO_TICKS(kTxSwitchMs));
    auto& b = buf_[static_cast<int>(ToneSide::Sweep)];
    for (int f = 0; f < kFrames; ++f) {
        const double ph = 2.0 * M_PI * hz * f / kSampleRate;
        const auto v = static_cast<std::int32_t>(kToneAmplitude * std::sin(ph));
        b[f * 2] = v;
        b[f * 2 + 1] = v;
    }
    play(ToneSide::Sweep);
}

/** Goertzel amplitude of hz in one channel of interleaved frames, dBFS. */
[[nodiscard]] float goertzelDbfs(const std::int32_t* rx, std::size_t frames, int ch, int hz)
{
    const double w = 2.0 * M_PI * hz / kSampleRate;
    const double k = 2.0 * std::cos(w);
    double s1 = 0.0;
    double s2 = 0.0;
    for (std::size_t f = 0; f < frames; ++f) {
        const double s0 = rx[f * 2 + ch] / 2147483648.0 + k * s1 - s2;
        s2 = s1;
        s1 = s0;
    }
    const double power = s1 * s1 + s2 * s2 - k * s1 * s2;
    const double amp = 2.0 * std::sqrt(std::max(power, 0.0)) / static_cast<double>(frames);
    return amp > 0.0 ? static_cast<float>(20.0 * std::log10(amp)) : -200.0F;
}

std::pair<float, float> EspI2sDuplex::captureToneDbfs(int hz)
{
    auto& rx = gRx;
    std::size_t got = 0;
    (void)i2s_channel_read(rx_, rx.data(), sizeof(rx), &got, 200);
    got = 0;
    if (i2s_channel_read(rx_, rx.data(), sizeof(rx), &got, 500) != ESP_OK || got < 16) {
        return {-200.0F, -200.0F};
    }
    const std::size_t frames = got / 8;
    return {goertzelDbfs(rx.data(), frames, 0, hz), goertzelDbfs(rx.data(), frames, 1, hz)};
}

std::string EspI2sDuplex::diag() const
{
    char d[200];
    std::snprintf(d, sizeof(d),
                  "TX: ultimo errore 0x%x con %u byte scritti su %u; RX anello: picco L "
                  "%.1f dBFS, primi campioni L %ld %ld %ld %ld\n",
                  static_cast<unsigned>(lastErr_.load()), lastWritten_.load(),
                  static_cast<unsigned>(sizeof(buf_[0])),
                  rxPeak_ > 0 ? 20.0 * std::log10(rxPeak_ / 2147483647.0) : -200.0,
                  static_cast<long>(rxHead_[0]), static_cast<long>(rxHead_[1]),
                  static_cast<long>(rxHead_[2]), static_cast<long>(rxHead_[3]));
    return d;
}

void EspI2sDuplex::close()
{
    running_ = false;
    for (int i = 0; i < 50 && !stopped_.load(); ++i) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    if (tx_ != nullptr) {
        (void)i2s_channel_disable(tx_);
        (void)i2s_del_channel(tx_);
        tx_ = nullptr;
    }
    if (rx_ != nullptr) {
        (void)i2s_channel_disable(rx_);
        (void)i2s_del_channel(rx_);
        rx_ = nullptr;
    }
}

// ---------------------------------------------------------------- line 1

struct DspStart {
    bool running = false;
    bool clocksOk = false;
    std::string log;
};

/** ADAU1452 v5 over SPI plus the existing OUT1 -> ESP32 tone capture. */
[[nodiscard]] DspStart startDsp(std::vector<LineVerdict>& out)
{
    DspStart s;
    s.log = board_v2::dspSelfTest();
    s.running = has(s.log, "SPI download ok") && has(s.log, "PLL_LOCK 0x0001");
    long bclk = 0;
    long lrclk = 0;
    if (const auto at = s.log.find("clocks: GPIO46 "); at != std::string::npos) {
        (void)std::sscanf(s.log.c_str() + at, "clocks: GPIO46 %ld Hz, GPIO47 %ld Hz",
                          &bclk, &lrclk);
    }
    s.clocksOk = std::labs(bclk - kBclkHz) < kBclkTolHz
                 && std::labs(lrclk - kLrclkHz) < kLrclkTolHz;
    out.push_back({"DSP avviato via SPI (core, PLL)",
                   s.running ? LineResult::Pass : LineResult::Fail, s.log});
    if (!s.running) {
        return s;
    }
    if (board_v2::espI2sLinkOff()) {
        out.push_back({"1 DSP OUT1 -> ESP32 GPIO42", LineResult::Skip,
                       "opzione 'I2S ESP32 spento' attiva su questa scheda"});
        return s;
    }
    // A tone captured with dBFS above the floor, and the clocks right.
    const bool tone = has(s.log, "tone    ESP32 tap") && !has(s.log, "tone    I2S RX: no data");
    char d[120];
    std::snprintf(d, sizeof(d), "BCLK %ld Hz, LRCLK %ld Hz (dettagli nel blocco DSP)",
                  bclk, lrclk);
    out.push_back({"1 DSP OUT1 -> ESP32 GPIO42",
                   s.clocksOk && tone ? LineResult::Pass : LineResult::Fail, d});
    return s;
}

// ---------------------------------------------------------------- line 2

/** VU ESP32 L/R for one TX phase. */
[[nodiscard]] std::pair<float, float> espPhase(EspI2sDuplex& io, ToneSide side)
{
    io.play(side);
    const Vu vu = readVuSettled();
    return {vu[kVuEspL], vu[kVuEspR]};
}

[[nodiscard]] LineResult judgeEspToDsp(std::pair<float, float> l, std::pair<float, float> r,
                                       std::pair<float, float> z, std::string& why)
{
    const bool lOk = l.first > kOnDb && l.first - l.second >= kContrastDb;
    const bool rOk = r.second > kOnDb && r.second - r.first >= kContrastDb;
    const bool zOk = l.first - z.first >= kContrastDb && r.second - z.second >= kContrastDb;
    if (lOk && rOk && zOk) {
        return LineResult::Pass;
    }
    if (l.second > kOnDb && r.first > kOnDb && l.second - l.first >= kContrastDb) {
        why = "L e R scambiati (WS invertito?)";
    } else if (l.first <= kOnDb && r.second <= kOnDb) {
        why = "nessun dato: linea ferma, R50 o pad 67 aperti";
    } else if (!zOk) {
        why = "livello alto anche con zeri: linea flottante o disturbata";
    } else {
        why = "contrasto incompleto";
    }
    return LineResult::Fail;
}

void lineEspToDsp(EspI2sDuplex& io, const char* title, std::vector<LineVerdict>& out)
{
    const auto l = espPhase(io, ToneSide::Left);
    // Extra loop: the ESP32 input to the line output and back on GPIO42.
    double loopHz = -1.0;
    if (board_v2::dsp().selectSource(core::ActiveSource::Bluetooth)  // v5 index 3 = ESP32
        && board_v2::dsp().setMuted(false)) {
        vTaskDelay(pdMS_TO_TICKS(kSettleMs));
        loopHz = io.captureLeftHz();
        (void)board_v2::dsp().setMuted(true);
    }
    const auto r = espPhase(io, ToneSide::Right);
    const auto z = espPhase(io, ToneSide::None);
    std::string why;
    const LineResult res = judgeEspToDsp(l, r, z, why);
    std::string d = fmt("tono L: VU L %.0f R %.0f dB; ", l.first, l.second)
                    + fmt("tono R: VU L %.0f R %.0f dB; ", r.first, r.second)
                    + fmt("zeri: VU L %.0f R %.0f dB\n", z.first, z.second);
    char extra[160];
    std::snprintf(extra, sizeof(extra),
                  "anello ESP32 -> DSP -> ESP32: %.0f Hz (atteso ~%d), scritture TX scadute %u\n",
                  loopHz, kToneHz, io.txTimeouts());
    d += extra;
    d += io.diag();
    d += io.counters();
    d += why;
    out.push_back({title, res, d});
}

// ---------------------------------------------------------------- line 3

[[nodiscard]] std::pair<float, float> radioVu()
{
    const Vu vu = readVuSettled();
    return {vu[kVuRadioL], vu[kVuRadioR]};
}

/** The kReads radio readings of the last radioVu(), L and R apart. */
[[nodiscard]] std::string radioReads(const char* label)
{
    std::string l = std::string("  ") + label + " letture L:";
    std::string r = std::string("  ") + label + " letture R:";
    for (const auto& v : gLastReads) {
        char w[12];
        std::snprintf(w, sizeof(w), " %.0f", v[kVuRadioL]);
        l += w;
        std::snprintf(w, sizeof(w), " %.0f", v[kVuRadioR]);
        r += w;
    }
    return l + "\n" + r + "\n";
}

/** No soft mute on the hiss (Si4684 RAM only, gone at the next reset). */
[[nodiscard]] std::string applySi4684NoiseSettings(si4684::Si4684Driver& si)
{
    return si.setProperty(kPropSoftMuteAtten, 0U)
               ? "soft mute 0 dB; "
               : "soft mute non cambiato; ";
}

/** Wake tone on (continuous, full amplitude) or off (AN649 p.81-82). */
[[nodiscard]] bool wakeTone(si4684::Si4684Driver& si, bool on)
{
    if (!on) {
        return si.setProperty(kPropWakeToneEnable, 0U).has_value();
    }
    return si.setProperty(kPropWakeTonePeriod, 0U)
           && si.setProperty(kPropWakeToneAmplitude, kWakeToneMaxAmplitude)
           && si.setProperty(kPropWakeToneEnable, 1U);
}

[[nodiscard]] bool contrast(std::pair<float, float> on, std::pair<float, float> off)
{
    return on.first - off.first >= kContrastDb && on.second - off.second >= kContrastDb;
}

/**
 * Known signal = the Si4684's own wake tone, against the tone off with
 * AUDIO_MUTE on: the tone must be loud on both channels and the mute at
 * least kContrastDb below it on each. The FM hiss with no antenna is only
 * reported: its level is not documented (2-ricerca.md R3).
 */
void siSweep(si4684::Si4684Driver& si, std::vector<LineVerdict>& out);

void lineSiToDsp(std::vector<LineVerdict>& out, bool sweep)
{
    auto& si = board_v2::si4684();
    std::string d;
    if (auto b = si.boot(si4684::Si4684Band::Fm, kXtalIbias, 0U, kXtalHz); !b) {
        out.push_back({"3 Si4684 -> DSP IN0", LineResult::Fail,
                       "boot FM (HOST_LOAD) fallito, errore "
                           + std::to_string(static_cast<int>(b.error()))});
        return;
    }
    const auto freq = core::FrequencyKHz::tryFromKhz(kFmKhz);
    if (!freq || !si.tuneFm(*freq)) {
        d += "sintonia 98,0 MHz fallita; ";
    }
    d += applySi4684NoiseSettings(si);
    const auto hiss = radioVu();
    const bool toneSet = wakeTone(si, true);
    const auto tone = radioVu();
    const std::string toneReads = radioReads("tono");
    const bool muteSet = wakeTone(si, false)
                         && si.setProperty(kPropAudioMute, kMuteBoth).has_value();
    const auto muted = radioVu();
    const std::string mutedReads = radioReads("muto");
    (void)si.setProperty(kPropAudioMute, 0U);
    const auto again = radioVu();
    d += fmt("fruscio FM (informativo): VU L %.0f R %.0f dB\n", hiss.first, hiss.second)
         + fmt("tono di sveglia 750 Hz: VU L %.0f R %.0f dB\n", tone.first, tone.second)
         + toneReads
         + fmt("tono spento + AUDIO_MUTE: VU L %.0f R %.0f dB\n", muted.first, muted.second)
         + mutedReads
         + fmt("muto tolto (informativo): VU L %.0f R %.0f dB\n", again.first, again.second);
    const bool toneLoud = tone.first > kWakeToneMinDb && tone.second > kWakeToneMinDb;
    LineResult res = LineResult::Fail;
    if (!toneSet || !muteSet) {
        d += "proprietà del Si4684 rifiutate: prova non valida";
    } else if (toneLoud && contrast(tone, muted)) {
        res = LineResult::Pass;
    } else if (tone.first <= kOnDb && tone.second <= kOnDb) {
        d += "il tono non arriva: linea ferma, clock IN0 o formato";
    } else if (!toneLoud) {
        d += "tono basso su un canale: formato o un canale";
    } else {
        d += "col muto il livello non scende di 30 dB: dati non dal Si4684 o linea disturbata";
    }
    out.push_back({"3 Si4684 DOUT -> DSP IN0", res, d});
    if (sweep && toneSet) {
        i2s_journal::partial(report(out));
        i2s_journal::step("scansione Si4684");
        siSweep(si, out);
    }
    gpio_set_level(static_cast<gpio_num_t>(board::pins::Si4684Rstb), 0);
}

// ---------------------------------------------------------------- sweeps

/** Phase step that spreads kReads instantaneous reads over one period. */
[[nodiscard]] std::uint32_t phaseStepFor(int hz)
{
    return static_cast<std::uint32_t>(1000000 / (hz * kReads));
}

[[nodiscard]] std::string sweepRow(int x, const char* unit, std::pair<float, float> v)
{
    char row[64];
    std::snprintf(row, sizeof(row), "  %5d %s: L %.1f R %.1f dB\n", x, unit, v.first, v.second);
    return row;
}

/** Both channels within kSweepTolDb of the expected value. */
[[nodiscard]] bool near(std::pair<float, float> v, std::pair<float, float> ref, float deltaDb)
{
    return std::fabs(v.first - ref.first - deltaDb) <= kSweepTolDb
           && std::fabs(v.second - ref.second - deltaDb) <= kSweepTolDb;
}

/** Wake tone of hz at amplitude amp (0-31), continuous; off first so the
 *  new values take effect (AN649 p.81-82). */
[[nodiscard]] bool wakeToneAt(si4684::Si4684Driver& si, int hz, int amp)
{
    return si.setProperty(kPropWakeToneEnable, 0U)
           && si.setProperty(kPropWakeToneFreq, static_cast<std::uint16_t>(hz))
           && si.setProperty(kPropWakeToneAmplitude, static_cast<std::uint16_t>(amp))
           && si.setProperty(kPropWakeTonePeriod, 0U)
           && si.setProperty(kPropWakeToneEnable, 1U);
}

/** Si4684 wake tone: amplitude 31..1 at 1 kHz must follow 20*log(n/31);
 *  the frequency curve is only reported (a square wave on a broadband
 *  meter; de-emphasis on the tone not documented, 2b R1). */
void siSweep(si4684::Si4684Driver& si, std::vector<LineVerdict>& out)
{
    std::string d = "ampiezza a 1000 Hz (atteso 20*log(n/31) rispetto a 31):\n";
    bool ok = true;
    std::pair<float, float> ref{};
    for (const int amp : kSiSweepAmp) {
        ok = wakeToneAt(si, kRefHz, amp) && ok;
        const auto v = radioVu();
        ref = amp == kSiSweepAmp[0] ? v : ref;
        const float want = 20.0F * std::log10(static_cast<float>(amp) / kSiSweepAmp[0]);
        const bool good = near(v, ref, want);
        ok = ok && good;
        d += sweepRow(amp, "n ", v);
        d += good ? "" : fmt("    fuori di oltre 1 dB (atteso %.1f dB): bit spostati o formato\n",
                             want, 0.0);
    }
    d += "frequenza ad ampiezza 31 (solo informativo):\n";
    std::pair<float, float> low{};
    std::pair<float, float> high{};
    for (const int hz : kSiSweepHz) {
        (void)wakeToneAt(si, hz, kSiSweepAmp[0]);
        const auto v = radioVu();
        low = hz == kSiSweepHz.front() ? v : low;
        high = v;
        d += sweepRow(hz, "Hz", v);
    }
    d += fmt("da 100 a 2000 Hz: L %+.1f R %+.1f dB", high.first - low.first,
             high.second - low.second);
    d += " (una de-enfasi 75 us sul tono darebbe circa -2,8 dB su un seno)\n";
    (void)si.setProperty(kPropWakeToneEnable, 0U);
    out.push_back({"Scansione Si4684 -> DSP IN0 (tono di sveglia)",
                   ok ? LineResult::Pass : LineResult::Fail, d});
}

/** ESP32 sine on IN2, read on the ESP32 meters: flat within kSweepTolDb
 *  from 100 Hz to 15 kHz on L and R (input meters are before any DSP
 *  processing, README v5). */
void espSweep(EspI2sDuplex& io, std::vector<LineVerdict>& out)
{
    std::string d = "seno -12 dBFS di picco su L e R, VU ESP32 (mediana su un periodo):\n";
    std::array<std::pair<float, float>, kSweepHz.size()> v{};
    std::pair<float, float> ref{};
    for (std::size_t i = 0; i < kSweepHz.size(); ++i) {
        io.playSine(kSweepHz[i]);
        const Vu vu = readVuSettled(phaseStepFor(kSweepHz[i]));
        v[i] = {vu[kVuEspL], vu[kVuEspR]};
        ref = kSweepHz[i] == kRefHz ? v[i] : ref;
        d += sweepRow(kSweepHz[i], "Hz", v[i]);
    }
    io.play(ToneSide::None);
    bool ok = true;
    for (std::size_t i = 0; i < kSweepHz.size(); ++i) {
        ok = ok && (kSweepHz[i] > kSweepJudgedMaxHz || near(v[i], ref, 0.0F));
    }
    d += ok ? "piatta entro 1 dB fino a 15 kHz\n" : "NON piatta entro 1 dB fino a 15 kHz\n";
    out.push_back({"Scansione ESP32 -> DSP IN2 (seno)", ok ? LineResult::Pass : LineResult::Fail,
                   d});
}

/** DSP test tone at each frequency, captured from OUT1 on the ESP32 with a
 *  Goertzel bin. The tone joins after dynamics, EQ and bass (2b R2): to the
 *  ESP32 only Limiter_Line (-1 dB) follows, transparent at -20 dB. */
void dspSweep(EspI2sDuplex& io, std::vector<LineVerdict>& out)
{
    auto& dsp = board_v2::dsp();
    const auto saved = dsp.readCell(kCellTestToneIncrement);
    io.play(ToneSide::None);
    if (!saved || !dsp.setTestSignal(adau1452::TestSignal::Tone) || !dsp.setMuted(false)) {
        out.push_back({"Scansione DSP OUT1 -> ESP32 (tono del DSP)", LineResult::Fail,
                       "cella TESTTONE_INCREMENT o tono di prova non accessibili"});
        return;
    }
    std::string d = "tono del DSP -20 dB, livello della sola frequenza sull'ESP32 (Goertzel):\n";
    std::array<std::pair<float, float>, kSweepHz.size()> v{};
    std::pair<float, float> ref{};
    for (std::size_t i = 0; i < kSweepHz.size(); ++i) {
        const float inc = 2.0F * static_cast<float>(kSweepHz[i]) / kSampleRate;
        (void)dsp.writeRawParam(kCellTestToneIncrement, inc);
        vTaskDelay(pdMS_TO_TICKS(kDspSettleMs));
        v[i] = io.captureToneDbfs(kSweepHz[i]);
        ref = kSweepHz[i] == kRefHz ? v[i] : ref;
        d += sweepRow(kSweepHz[i], "Hz", v[i]);
    }
    (void)dsp.writeRawParam(kCellTestToneIncrement,
                            2.0F * static_cast<float>(kRefHz) / kSampleRate);
    vTaskDelay(pdMS_TO_TICKS(kDspSettleMs));
    d += fmt("controllo formula a 1000 Hz: passaggi per lo zero %.0f Hz\n",
             io.captureLeftHz(), 0.0);
    (void)dsp.setTestSignal(adau1452::TestSignal::Off);
    (void)dsp.setMuted(true);
    (void)dsp.writeCell(kCellTestToneIncrement, *saved);
    bool ok = ref.first > kOnDb && ref.second > kOnDb;
    for (std::size_t i = 0; i < kSweepHz.size(); ++i) {
        ok = ok && (kSweepHz[i] > kSweepJudgedMaxHz || near(v[i], ref, 0.0F));
    }
    d += ok ? "piatta entro 1 dB fino a 15 kHz; cella rimessa com'era\n"
            : "NON piatta entro 1 dB fino a 15 kHz, o 1 kHz assente (formula "
              "dell'incremento da rivedere); cella rimessa com'era\n";
    out.push_back({"Scansione DSP OUT1 -> ESP32 (tono del DSP)",
                   ok ? LineResult::Pass : LineResult::Fail, d});
}

[[nodiscard]] const char* name(LineResult r)
{
    switch (r) {
    case LineResult::Pass:
        return "PASS";
    case LineResult::Fail:
        return "FAIL";
    case LineResult::Skip:
        return "SALTATA";
    case LineResult::Info:
        return "INFO";
    case LineResult::NotTestable:
    default:
        return "NON PROVABILE DA SOLA";
    }
}

/** Line 2 with one wiring of the ESP32 I2S; false if it did not open. */
[[nodiscard]] std::unique_ptr<EspI2sDuplex> espLine(I2sWiring wiring, const char* title,
                                                   std::vector<LineVerdict>& out)
{
    // On the heap: four tone buffers do not fit the task stack.
    auto io = std::make_unique<EspI2sDuplex>(wiring);
    if (!io->open()) {
        out.push_back({title, LineResult::Fail,
                       wiring == I2sWiring::Split ? "I2S0 (TX) o I2S1 (RX) non si aprono"
                                                  : "il controller non si apre"});
        return nullptr;
    }
    lineEspToDsp(*io, title, out);
    return io;
}

/** Line 2 three times: TX and RX on I2S1, on I2S0 (the certified
 *  driver), then on two controllers (the radio's sink); the sweeps on the
 *  last. 22/12 board 3: 366 TX writes timed
 *  out with 0 bytes and the loop RX stuck on one value. */
void espLines(const RunOptions& options, std::vector<LineVerdict>& out)
{
    i2s_journal::step("linea 2");
    if (auto io = espLine(I2sWiring::Duplex, "2 ESP32 GPIO48 -> DSP IN2", out)) {
        io->close();
    }
    i2s_journal::partial(report(out));
    i2s_journal::step("linea 2, driver certificato");
    if (auto io = espLine(I2sWiring::DuplexI2s0,
                          "2c ESP32 GPIO48 -> DSP IN2, I2S0 TX+RX (driver certificato)", out)) {
        io->close();
    }
    i2s_journal::partial(report(out));
    i2s_journal::step("linea 2, canali separati");
    auto io = espLine(I2sWiring::Split, "2b ESP32 GPIO48 -> DSP IN2, TX e RX separati", out);
    if (!io) {
        return;
    }
    if (options.sweepEsp) {
        i2s_journal::partial(report(out));
        i2s_journal::step("scansione ESP32");
        espSweep(*io, out);
    }
    if (options.sweepDsp) {
        i2s_journal::partial(report(out));
        i2s_journal::step("scansione DSP");
        dspSweep(*io, out);
    }
}

/** The lines in one analog cycle; temps collects the heat log. */
void runLines(const RunOptions& options, std::vector<LineVerdict>& out, std::string& temps)
{
    AnalogCycle analog;
    if (!analog.on() || !board_v2::initBuses()) {
        out.push_back({"3V3_AUDIO e bus", LineResult::Fail, "accensione o bus falliti"});
        return;
    }
    // Si4684 held in reset until its own step, as /api/analog does.
    const auto rst = static_cast<gpio_num_t>(board::pins::Si4684Rstb);
    gpio_set_level(rst, 0);
    gpio_set_direction(rst, GPIO_MODE_OUTPUT);
    i2s_journal::step("avvio DSP");
    const DspStart dsp = startDsp(out);
    temps += chip_temp::snapshot("DSP avviato");
    i2s_journal::partial(report(out));
    if (!dsp.running) {
        return;
    }
    if (options.phoneSeconds > 0) {
        i2s_journal::step("prova col telefono");
        phoneToDsp(out, options.phoneSeconds);
        temps += chip_temp::snapshot("dopo la prova col telefono");
        return;
    }
    if (board_v2::espI2sLinkOff()) {
        out.push_back({"2 ESP32 GPIO48 -> DSP IN2", LineResult::Skip,
                       "opzione 'I2S ESP32 spento': nessun clock su GPIO46/47"});
    } else {
        espLines(options, out);
    }
    temps += chip_temp::snapshot("dopo linee 1-2");
    i2s_journal::partial(report(out));
    i2s_journal::step("linea 3");
    lineSiToDsp(out, options.sweepRadio);
    temps += chip_temp::snapshot("dopo linea 3");
    i2s_journal::partial(report(out) + temps);
    lineBtAndToslink(out);
    i2s_journal::partial(report(out) + temps);
    i2s_journal::step("spegnimento analogica");
}

} // namespace

std::vector<LineVerdict> run(const RunOptions& options)
{
    std::vector<LineVerdict> out;
    // A run that a reset stopped left its journal: show it, then start anew.
    if (const std::string prev = i2s_journal::previousRun(); !prev.empty()) {
        out.push_back({"Prova precedente (solo informativo)", LineResult::Info, prev});
    }
    i2s_journal::begin();
    chooseSourceProfile(options.sourceProfile);
    board_v2::ignoreEspI2sOption(options.forceEspI2s);
    if (board_v2::espI2sDisabled()) {
        out.push_back({"Opzione 'I2S ESP32 spento' della scheda", LineResult::Skip,
                       options.forceEspI2s
                           ? "attiva, ignorata per questa prova (forza_esp_i2s=1)"
                           : "attiva: linee 1 e 2 saltate (forza_esp_i2s=1 per provarle)"});
    }
    // Heat log (Michele 22/12): start, during, and end with the analog side
    // off again (runLines has returned, so AnalogCycle is gone).
    std::string temps = chip_temp::snapshot("inizio, analogica spenta");
    runLines(options, out, temps);
    temps += chip_temp::snapshot("fine, analogica spenta");
    out.push_back({"Temperature (solo informativo)", LineResult::Info, temps});
    i2s_journal::end();
    return out;
}

std::string report(const std::vector<LineVerdict>& verdicts)
{
    std::string text;
    int fails = 0;
    for (const auto& v : verdicts) {
        text += "[" + std::string(name(v.result)) + "] " + v.line + "\n    ";
        for (const char c : v.detail) {
            text += c;
            if (c == '\n') {
                text += "    ";
            }
        }
        text += "\n";
        fails += v.result == LineResult::Fail ? 1 : 0;
    }
    text += fails == 0 ? "RISULTATO: nessun FAIL\n"
                       : "RISULTATO: " + std::to_string(fails) + " FAIL\n";
    return text;
}

} // namespace i2s_line_test

#endif // CONFIG_DIGIRADIO_I2S_TEST
