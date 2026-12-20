/**
 * @file    Adau1452Driver.cpp
 * @brief   Adau1452Driver implementation.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * @author  Michele Bigi
 * @date    2026-10-31
 */

#include "adau1452/Adau1452Driver.hpp"

#include "adau1452/Adau1452Cells.hpp"

#include "core/BiquadDesign.hpp"
#include "core/DspProgram.hpp"

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/task.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace adau1452 {

namespace {

constexpr char kTag[] = "Adau1452";

constexpr std::uint16_t kRegPllEnable = 0xF003U;
constexpr std::uint16_t kRegHibernate = 0xF400U;
constexpr std::uint16_t kRegStartCore = 0xF402U;
constexpr std::uint16_t kRegCoreStatus = 0xF405U;
constexpr std::uint16_t kRegPanicFlag = 0xF427U;
constexpr std::uint16_t kRegPanicCode = 0xF428U;
constexpr std::uint16_t kRegFirst = 0xF000U;
constexpr std::uint16_t kRegSoftReset = 0xF890U;
/** Program memory, 8192 words from 0xC000 (where the export writes it). */
constexpr std::uint16_t kProgramFirst = 0xC000U;
constexpr std::uint16_t kProgramEnd = 0xE000U;

/** Table 62, fixed since SigmaStudio 3.14. */
constexpr std::uint16_t kSafeloadData = 0x6000U;
constexpr std::uint16_t kSafeloadAddress = 0x6005U;
constexpr std::uint16_t kSafeloadCount = 0x6006U;
constexpr std::size_t kSafeloadMaxWords = 5U;

/** Table 36: chip address 0, LSB is R/W. */
constexpr std::uint8_t kWrite = 0x00U;
constexpr std::uint8_t kRead = 0x01U;
constexpr std::size_t kHeaderBytes = 3U;
/** Stays under the bus limit and on a multiple of every word size. */
constexpr std::size_t kBlockBytes = 4080U;
constexpr int kSpiHz = 10 * 1000 * 1000;

constexpr int kResetLowMs = 10;
/** Table 27: maximum PLL lock time 10.666 ms. */
constexpr int kPllLockMs = 11;
constexpr int kSelfBootPollMs = 20;
/** Band 0 is the program's fixed high-pass, as on v1: never overwritten. */
constexpr std::uint8_t kFixedHighPassBand = 0U;
/** First EQ stage that core::EqProfile does not reach (v5 has ten). */
constexpr std::size_t kFirstExtraStage = core::EqBandIndex::kBandCount;
/** SOURCEMUTE ramps with the default hardware slew; this covers it with
 *  margin. To measure on the board. */
constexpr int kSourceMuteMs = 40;
constexpr float kSampleRate = 48000.0F;
constexpr unsigned kMaxToslinkDelayMs = 150U;
/** AUTOLEVEL_MAX_GAIN_DB holds dB / 20log10(2): 12 dB compiles to 1.993. */
constexpr float kDbPerOctave = 6.0205999F;
constexpr float kFloorDb = -96.0F;
/** Three attempts of a full 25AA1024 at the 1 MHz the data sheet allows. */
constexpr int kSelfBootTimeoutMs = 4000;

/** Bytes per address step: registers 2; program and data memory 4 (the
 *  export has 706 program words in 2824 bytes). */
[[nodiscard]] std::size_t wordBytes(std::uint16_t address) noexcept
{
    return address >= kRegFirst ? 2U : 4U;
}

/** Program mux inputs. core::ActiveSource::Bluetooth is the ESP32 stream, as
 *  on v1; input 1, the BT1058's own audio, has no ActiveSource yet. */
[[nodiscard]] std::int32_t muxIndex(core::ActiveSource source) noexcept
{
    switch (source) {
    case core::ActiveSource::Radio:
        return 0;
    case core::ActiveSource::Beep:
        return 2;
    case core::ActiveSource::Bluetooth:
    default:
        return 3;
    }
}

/** From identity to the compiled value as t goes 0 to 1, as v1 did. */
[[nodiscard]] std::int32_t blend(std::uint32_t compiled, float identity,
                                 float t) noexcept
{
    const float value =
        static_cast<float>(static_cast<std::int32_t>(compiled)) / 16777216.0F;
    return static_cast<std::int32_t>(
        std::lround((identity + (value - identity) * t) * 16777216.0F));
}

/** ADAU145x parameters are 8.24, not the 8.23 of the ADAU1701 helpers. */
[[nodiscard]] std::int32_t toFixpoint824(float value) noexcept
{
    constexpr double kOne = 16777216.0;
    const double scaled = static_cast<double>(value) * kOne;
    return static_cast<std::int32_t>(std::clamp(scaled, -2147483648.0,
                                                2147483647.0));
}

[[nodiscard]] std::int32_t gainToFixpoint(core::GainDb gain) noexcept
{
    return toFixpoint824(gain.linear());
}

/** BiquadCoefficients calls the feedback terms a0 (the export's A1) and a1
 *  (its A2), with the program's sign. */
[[nodiscard]] Biquad peaking(core::FrequencyHz center, core::GainDb gain,
                             float q)
{
    const core::BiquadCoefficients c = core::designPeakingEq(center, gain, q);
    return {c.b0, c.b1, c.b2, c.a0, c.a1};
}

/** Address order of the export: b2 b1 b0 a2 a1. */
[[nodiscard]] std::array<std::int32_t, 5> stageWords(const Biquad& b) noexcept
{
    return {toFixpoint824(b.b2), toFixpoint824(b.b1), toFixpoint824(b.b0),
            toFixpoint824(b.a2), toFixpoint824(b.a1)};
}

/** Meter word to dB. The v5 README leaves open whether the level detector
 *  writes linear 8.24 or dB: linear is assumed, to check on the board. */
[[nodiscard]] float meterDb(std::int32_t raw) noexcept
{
    const float linear = std::fabs(static_cast<float>(raw) / 16777216.0F);
    return linear < 1e-5F ? kFloorDb
                          : std::max(kFloorDb, 20.0F * std::log10(linear));
}

[[nodiscard]] bool coreIsRunning(std::uint16_t status) noexcept
{
    // CORE_STATUS 1 running, 3 sleeping between samples, 4 stalled briefly.
    const unsigned state = status & 0x7U;
    return state == 1U || state == 3U || state == 4U;
}

class ScopedLock {
public:
    explicit ScopedLock(SemaphoreHandle_t lock) : lock_(lock)
    {
        xSemaphoreTakeRecursive(lock_, portMAX_DELAY);
    }
    ~ScopedLock() { xSemaphoreGiveRecursive(lock_); }
    ScopedLock(const ScopedLock&) = delete;
    ScopedLock& operator=(const ScopedLock&) = delete;

private:
    SemaphoreHandle_t lock_;
};

} // namespace

Adau1452Driver::Adau1452Driver(Adau1452Pins pins,
                               core::IDspProgramSource& programSource)
    : pins_(pins)
    , programSource_(programSource)
    , device_(nullptr)
    , lock_(nullptr)
    , booted_(false)
    , selfBooted_(false)
    , foreign_(false)
{
}

std::expected<void, Adau1452Error> Adau1452Driver::ensureDevice()
{
    if (lock_ == nullptr) {
        // Recursive: safeload() and selectSource() hold it across the
        // transfers, which take it too, so the SigmaStudio+ bridge can
        // never slip a write into the middle of a sequence.
        lock_ = xSemaphoreCreateRecursiveMutex();
    }
    if (device_ != nullptr) {
        return {};
    }
    spi_device_interface_config_t cfg = {};
    cfg.clock_speed_hz = kSpiHz;
    cfg.mode = 3; // SPI Slave Port section: CPOL = CPHA = 1
    cfg.spics_io_num = pins_.csGpio;
    cfg.queue_size = 1;
    spi_device_handle_t dev = nullptr;
    if (lock_ == nullptr
        || spi_bus_add_device(static_cast<spi_host_device_t>(pins_.spiHost),
                              &cfg, &dev) != ESP_OK) {
        return std::unexpected(Adau1452Error::SpiFailed);
    }
    device_ = dev;
    return {};
}

std::expected<void, Adau1452Error> Adau1452Driver::ensureReady() const
{
    if (!booted_) {
        return std::unexpected(Adau1452Error::NotBooted);
    }
    if (!cells::kAvailable) {
        return std::unexpected(Adau1452Error::CellsMissing);
    }
    if (foreign_) {
        return std::unexpected(Adau1452Error::ForeignProgram);
    }
    return {};
}

std::expected<void, Adau1452Error> Adau1452Driver::transfer(
    std::uint8_t rw, std::uint16_t address, std::span<const std::uint8_t> tx,
    std::span<std::uint8_t> rx)
{
    ScopedLock guard(lock_);
    const std::size_t total = kHeaderBytes + std::max(tx.size(), rx.size());
    auto* buffer = static_cast<std::uint8_t*>(
        heap_caps_calloc(total, 1U, MALLOC_CAP_DMA | MALLOC_CAP_8BIT));
    if (buffer == nullptr) {
        return std::unexpected(Adau1452Error::SpiFailed);
    }
    buffer[0] = rw;
    buffer[1] = static_cast<std::uint8_t>(address >> 8);
    buffer[2] = static_cast<std::uint8_t>(address & 0xFFU);
    if (!tx.empty()) {
        std::memcpy(buffer + kHeaderBytes, tx.data(), tx.size());
    }
    spi_transaction_t txn = {};
    txn.length = total * 8U;
    txn.tx_buffer = buffer;
    txn.rx_buffer = rx.empty() ? nullptr : buffer;
    const esp_err_t err = spi_device_transmit(
        static_cast<spi_device_handle_t>(device_), &txn);
    if (err == ESP_OK && !rx.empty()) {
        std::memcpy(rx.data(), buffer + kHeaderBytes, rx.size());
    }
    heap_caps_free(buffer);
    if (err != ESP_OK) {
        return std::unexpected(Adau1452Error::SpiFailed);
    }
    return {};
}

std::expected<void, Adau1452Error> Adau1452Driver::writeBlock(
    std::uint16_t address, std::span<const std::uint8_t> data)
{
    const std::size_t step = wordBytes(address);
    std::size_t done = 0U;
    while (done < data.size()) {
        const std::size_t chunk = std::min(kBlockBytes, data.size() - done);
        const auto at = static_cast<std::uint16_t>(address + done / step);
        if (auto sent = transfer(kWrite, at, data.subspan(done, chunk), {});
            !sent) {
            return sent;
        }
        done += chunk;
    }
    return {};
}

std::expected<void, Adau1452Error> Adau1452Driver::writeRegister(
    std::uint16_t address, std::uint16_t value)
{
    const std::array<std::uint8_t, 2> data = {
        static_cast<std::uint8_t>(value >> 8),
        static_cast<std::uint8_t>(value & 0xFFU),
    };
    return transfer(kWrite, address, data, {});
}

std::expected<std::uint16_t, Adau1452Error> Adau1452Driver::readRegister(
    std::uint16_t address)
{
    std::array<std::uint8_t, 2> data = {};
    if (auto got = transfer(kRead, address, {}, data); !got) {
        return std::unexpected(got.error());
    }
    return static_cast<std::uint16_t>((data[0] << 8) | data[1]);
}

std::expected<void, Adau1452Error> Adau1452Driver::writeCell(
    std::uint16_t address, std::int32_t value)
{
    const auto raw = static_cast<std::uint32_t>(value);
    const std::array<std::uint8_t, 4> data = {
        static_cast<std::uint8_t>(raw >> 24),
        static_cast<std::uint8_t>(raw >> 16),
        static_cast<std::uint8_t>(raw >> 8),
        static_cast<std::uint8_t>(raw),
    };
    return transfer(kWrite, address, data, {});
}

std::expected<std::int32_t, Adau1452Error> Adau1452Driver::readCell(
    std::uint16_t address)
{
    std::array<std::uint8_t, 4> data = {};
    if (auto got = transfer(kRead, address, {}, data); !got) {
        return std::unexpected(got.error());
    }
    return static_cast<std::int32_t>(
        (static_cast<std::uint32_t>(data[0]) << 24)
        | (static_cast<std::uint32_t>(data[1]) << 16)
        | (static_cast<std::uint32_t>(data[2]) << 8) | data[3]);
}

std::expected<void, Adau1452Error> Adau1452Driver::resetIntoSpiMode(
    bool selfBoot)
{
    booted_ = false;
    selfBooted_ = false;
    foreign_ = false;
    if (auto dev = ensureDevice(); !dev) {
        return dev;
    }
    const auto reset = static_cast<gpio_num_t>(pins_.resetGpio);
    const auto boot = static_cast<gpio_num_t>(pins_.selfBootGpio);
    gpio_set_level(reset, 0);
    if (gpio_set_direction(reset, GPIO_MODE_OUTPUT) != ESP_OK) {
        return std::unexpected(Adau1452Error::SpiFailed);
    }
    gpio_set_level(boot, 0);
    if (gpio_set_direction(boot, selfBoot ? GPIO_MODE_DISABLE
                                          : GPIO_MODE_OUTPUT) != ESP_OK) {
        return std::unexpected(Adau1452Error::SpiFailed);
    }
    vTaskDelay(pdMS_TO_TICKS(kResetLowMs));
    gpio_set_level(reset, 1);
    vTaskDelay(pdMS_TO_TICKS(kPllLockMs));
    gpio_set_direction(boot, GPIO_MODE_DISABLE);

    // SPI Slave Port section: three dummy writes count as the three SS
    // toggles and are not acknowledged. The port stays in SPI until reset.
    for (int i = 0; i < 3; ++i) {
        if (auto dummy = writeRegister(kRegFirst, 0U); !dummy) {
            return dummy;
        }
    }
    return {};
}

std::expected<bool, Adau1452Error> Adau1452Driver::waitForSelfBoot()
{
    for (int waited = 0; waited < kSelfBootTimeoutMs;
         waited += kSelfBootPollMs) {
        const auto status = readRegister(kRegCoreStatus);
        if (!status) {
            return std::unexpected(status.error());
        }
        if (coreIsRunning(*status)) {
            return true;
        }
        const auto panic = readRegister(kRegPanicFlag);
        if (!panic) {
            return std::unexpected(panic.error());
        }
        if (*panic != 0U) {
            const auto code = readRegister(kRegPanicCode);
            ESP_LOGW(kTag, "self boot failed, panic code 0x%04X",
                     code ? *code : 0xFFFFU);
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(kSelfBootPollMs));
    }
    ESP_LOGW(kTag, "no self boot within %d ms", kSelfBootTimeoutMs);
    return false;
}

std::expected<void, Adau1452Error> Adau1452Driver::download(
    const core::DspProgram& program)
{
    booted_ = false;
    for (const core::RegisterWrite& write : program.writes()) {
        std::span<const std::uint8_t> data = write.data();
        const std::array<std::uint8_t, 2> patched = {
            static_cast<std::uint8_t>(overrideValue_ >> 8),
            static_cast<std::uint8_t>(overrideValue_)};
        if (overrideAddress_ != 0U && write.address() == overrideAddress_
            && data.size() == patched.size()) {
            ESP_LOGW(kTag, "register 0x%04X: 0x%02X%02X -> 0x%04X (board override)",
                     overrideAddress_, data[0], data[1], overrideValue_);
            data = patched;
        }
        if (auto sent = writeBlock(write.address(), data); !sent) {
            return std::unexpected(Adau1452Error::DownloadFailed);
        }
        // Waits of Table 27, which the export has as separate delay steps.
        if (write.address() == kRegPllEnable) {
            vTaskDelay(pdMS_TO_TICKS(kPllLockMs));
        } else if (write.address() == kRegHibernate
                   || write.address() == kRegStartCore) {
            vTaskDelay(pdMS_TO_TICKS(1));
        }
    }
    const auto status = readRegister(kRegCoreStatus);
    if (!status || !coreIsRunning(*status)) {
        ESP_LOGE(kTag, "core not running after download");
        return std::unexpected(Adau1452Error::DownloadFailed);
    }
    booted_ = true;
    return {};
}

std::expected<void, Adau1452Error> Adau1452Driver::boot(bool skipSelfBoot)
{
    if (!skipSelfBoot) {
        if (auto spi = resetIntoSpiMode(true); !spi) {
            return spi;
        }
        const auto selfBoot = waitForSelfBoot();
        if (!selfBoot) {
            return std::unexpected(selfBoot.error());
        }
        if (*selfBoot) {
            if (overrideAddress_ != 0U) {
                (void)writeRegister(overrideAddress_, overrideValue_);
                ESP_LOGW(kTag, "register 0x%04X = 0x%04X after self boot (board override)",
                         overrideAddress_, overrideValue_);
            }
            booted_ = true;
            selfBooted_ = true;
            ESP_LOGI(kTag, "running from the self boot EEPROM");
            return {};
        }
    }
    auto program = programSource_.loadProgram();
    if (!program) {
        ESP_LOGE(kTag, "no self boot and no program to download");
        return std::unexpected(Adau1452Error::ProgramMissing);
    }
    // A clean start rather than a download into a chip left in panic.
    if (auto spi = resetIntoSpiMode(false); !spi) {
        return spi;
    }
    ESP_LOGI(kTag, "downloading the program over SPI");
    return download(*program);
}

std::expected<void, Adau1452Error> Adau1452Driver::safeload(
    std::uint16_t target, std::span<const std::int32_t> words)
{
    if (words.empty() || words.size() > kSafeloadMaxWords) {
        return std::unexpected(Adau1452Error::InvalidParameter);
    }
    ScopedLock guard(lock_);
    for (std::size_t i = 0U; i < words.size(); ++i) {
        const auto slot = static_cast<std::uint16_t>(kSafeloadData + i);
        if (auto sent = writeCell(slot, words[i]); !sent) {
            return sent;
        }
    }
    if (auto sent = writeCell(kSafeloadAddress, target); !sent) {
        return sent;
    }
    if (auto sent = writeCell(kSafeloadCount,
                              static_cast<std::int32_t>(words.size()));
        !sent) {
        return sent;
    }
    // Step 5 of the procedure: one frame, 21 us at 48 kHz; a tick covers it
    // and keeps the next caller from writing during the transfer.
    vTaskDelay(1);
    return {};
}

std::expected<void, Adau1452Error> Adau1452Driver::writeRaw(
    std::uint16_t address, std::span<const std::uint8_t> data)
{
    if (auto dev = ensureDevice(); !dev) {
        return dev;
    }
    const bool program = address >= kProgramFirst && address < kProgramEnd;
    if ((program || address == kRegSoftReset) && !foreign_) {
        foreign_ = true;
        ESP_LOGW(kTag, "SigmaStudio+ is loading a program: firmware audio "
                       "settings paused until the next boot");
    }
    return writeBlock(address, data);
}

std::expected<void, Adau1452Error> Adau1452Driver::safeloadRaw(
    std::uint16_t address, std::span<const std::uint8_t> data)
{
    constexpr std::size_t kWordBytes = 4U;
    if (auto dev = ensureDevice(); !dev) {
        return dev;
    }
    if (data.size() % kWordBytes != 0U) {
        return std::unexpected(Adau1452Error::InvalidParameter);
    }
    std::array<std::int32_t, kSafeloadMaxWords> words = {};
    for (std::size_t done = 0U; done < data.size() / kWordBytes;) {
        const std::size_t count =
            std::min(kSafeloadMaxWords, data.size() / kWordBytes - done);
        for (std::size_t i = 0U; i < count; ++i) {
            const std::uint8_t* p = &data[(done + i) * kWordBytes];
            words[i] = static_cast<std::int32_t>(
                (static_cast<std::uint32_t>(p[0]) << 24)
                | (static_cast<std::uint32_t>(p[1]) << 16)
                | (static_cast<std::uint32_t>(p[2]) << 8) | p[3]);
        }
        const auto target = static_cast<std::uint16_t>(address + done);
        if (auto sent = safeload(target,
                                 std::span<const std::int32_t>(words.data(),
                                                               count));
            !sent) {
            return sent;
        }
        done += count;
    }
    return {};
}

std::expected<void, Adau1452Error> Adau1452Driver::readRaw(
    std::uint16_t address, std::span<std::uint8_t> data)
{
    if (auto dev = ensureDevice(); !dev) {
        return dev;
    }
    const std::size_t step = wordBytes(address);
    for (std::size_t done = 0U; done < data.size();) {
        const std::size_t chunk = std::min(kBlockBytes, data.size() - done);
        const auto at = static_cast<std::uint16_t>(address + done / step);
        if (auto got = transfer(kRead, at, {}, data.subspan(done, chunk));
            !got) {
            return got;
        }
        done += chunk;
    }
    return {};
}

std::expected<void, Adau1452Error> Adau1452Driver::selectSource(
    core::ActiveSource source)
{
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    // v5 README: mute, index, unmute, so the switch does not click.
    ScopedLock guard(lock_);
    if (auto sent = writeStereo(cells::kSourceMute, 0); !sent) {
        return sent;
    }
    vTaskDelay(pdMS_TO_TICKS(kSourceMuteMs));
    // SIGMASTUDIOTYPE_INTEGER in the export: a plain index, not 8.24.
    const std::array<std::int32_t, 1> index = {muxIndex(source)};
    if (auto sent = safeload(cells::kSourceSelect, index); !sent) {
        return sent;
    }
    return writeStereo(cells::kSourceMute, toFixpoint824(1.0F));
}

std::expected<void, Adau1452Error> Adau1452Driver::setMasterVolume(
    core::GainDb left, core::GainDb right)
{
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    const std::array<std::int32_t, 1> l = {gainToFixpoint(left)};
    if (auto sent = safeload(cells::kMasterLeft, l); !sent) {
        return sent;
    }
    const std::array<std::int32_t, 1> r = {gainToFixpoint(right)};
    return safeload(cells::kMasterRight, r);
}

std::expected<void, Adau1452Error> Adau1452Driver::setEqBand(
    core::EqBandIndex band, core::GainDb gain, core::FrequencyHz center, float q)
{
    if (band.value() == kFixedHighPassBand) {
        return std::unexpected(Adau1452Error::InvalidParameter);
    }
    return setEqStage(band.value(), peaking(center, gain, q));
}

std::expected<void, Adau1452Error> Adau1452Driver::applyEq(
    const core::EqProfile& eq)
{
    for (std::uint8_t i = kFixedHighPassBand + 1U;
         i < core::EqBandIndex::kBandCount; ++i) {
        const auto index = core::EqBandIndex::tryFromIndex(i);
        if (!index) {
            return std::unexpected(Adau1452Error::InvalidParameter);
        }
        const core::EqBandSettings& band = eq.band(*index);
        if (auto sent = setEqBand(*index, band.gain, band.center, band.q);
            !sent) {
            return sent;
        }
    }
    return {};
}

std::expected<void, Adau1452Error> Adau1452Driver::setBeepEnabled(bool enabled)
{
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    const std::array<std::int32_t, 1> value = {
        enabled ? toFixpoint824(1.0F) : 0};
    return safeload(cells::kBeepEnable, value);
}

std::expected<void, Adau1452Error> Adau1452Driver::writeBassBlock(
    std::size_t block, float t)
{
    // Filter order b0 b2 b1 a2 a1: only b0 is 1 in the identity filter.
    std::array<std::int32_t, 5> filter = {};
    for (std::size_t i = 0U; i < filter.size(); ++i) {
        filter[i] = blend(cells::kBassFilterValues[block][i],
                          i == 0U ? 1.0F : 0.0F, t);
    }
    if (auto sent = safeload(cells::kBassFilter[block], filter); !sent) {
        return sent;
    }
    std::array<std::int32_t, kSafeloadMaxWords> words = {};
    const auto& table = cells::kBassTableValues[block];
    for (std::size_t at = 0U; at < table.size(); at += words.size()) {
        for (std::size_t i = 0U; i < words.size(); ++i) {
            words[i] = blend(table[at + i], 1.0F, t);
        }
        const auto cell =
            static_cast<std::uint16_t>(cells::kBassTable[block] + at);
        if (auto sent = safeload(cell, words); !sent) {
            return sent;
        }
    }
    return {};
}

std::expected<void, Adau1452Error> Adau1452Driver::setBassBoostLevel(
    core::EnhanceLevel level)
{
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    for (std::size_t block = 0U; block < cells::kBassFilter.size(); ++block) {
        if (auto sent = writeBassBlock(block, level.fraction()); !sent) {
            return sent;
        }
    }
    return {};
}

std::expected<void, Adau1452Error> Adau1452Driver::setStereoSpreadLevel(
    core::EnhanceLevel level)
{
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    const float t = level.fraction();
    const std::array<std::int32_t, 1> spread = {
        blend(cells::kSpreadLevelValue, 0.0F, t)};
    if (auto sent = safeload(cells::kSpreadLevel, spread); !sent) {
        return sent;
    }
    const std::array<std::int32_t, 1> alpha = {
        blend(cells::kAlphaSpreadValue, 0.0F, t)};
    return safeload(cells::kAlphaSpread, alpha);
}

std::expected<void, Adau1452Error> Adau1452Driver::writeRawParam(
    unsigned address, float value)
{
    if (!booted_) {
        return std::unexpected(Adau1452Error::NotBooted);
    }
    const std::array<std::int32_t, 1> word = {toFixpoint824(value)};
    return safeload(static_cast<std::uint16_t>(address), word);
}

std::expected<void, Adau1452Error> Adau1452Driver::applyProfile(
    const core::AudioProfile& profile)
{
    if (auto sent = selectSource(profile.activeSource); !sent) {
        return sent;
    }
    if (auto sent = applyEq(profile.eq); !sent) {
        return sent;
    }
    if (auto sent = setMasterVolume(profile.masterLeft, profile.masterRight);
        !sent) {
        return sent;
    }
    if (auto sent = setBassBoostLevel(profile.enhancements.bass); !sent) {
        return sent;
    }
    return setStereoSpreadLevel(profile.enhancements.stereo);
}

std::expected<void, Adau1452Error> Adau1452Driver::writeStereo(
    const std::array<std::uint16_t, 2>& cells, std::int32_t value)
{
    const std::array<std::int32_t, 1> word = {value};
    for (const std::uint16_t cell : cells) {
        if (auto sent = safeload(cell, word); !sent) {
            return sent;
        }
    }
    return {};
}

std::expected<void, Adau1452Error> Adau1452Driver::setMuted(bool muted)
{
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    // Mute cells pass the signal at 1.0 (the compiled default).
    return writeStereo(cells::kMute, muted ? 0 : toFixpoint824(1.0F));
}

std::expected<void, Adau1452Error> Adau1452Driver::setLoudnessLevel(
    float linear)
{
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    const std::array<std::int32_t, 1> word = {
        toFixpoint824(std::clamp(linear, 0.0F, 1.0F))};
    return safeload(cells::kLoudnessLevel, word);
}

std::expected<void, Adau1452Error> Adau1452Driver::setSourceTrim(
    TrimInput input, core::GainDb gain)
{
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    const auto first = static_cast<std::size_t>(input) * 2U;
    const std::array<std::uint16_t, 2> pairCells = {cells::kTrim[first],
                                                    cells::kTrim[first + 1U]};
    return writeStereo(pairCells, gainToFixpoint(gain));
}

std::expected<void, Adau1452Error> Adau1452Driver::setEqStage(
    std::size_t stage, const Biquad& biquad)
{
    if (stage >= cells::kEqBand.size()) {
        return std::unexpected(Adau1452Error::InvalidParameter);
    }
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    return safeload(cells::kEqBand[stage], stageWords(biquad));
}

std::expected<void, Adau1452Error> Adau1452Driver::setExtraEqBand(
    std::size_t stage, core::GainDb gain, core::FrequencyHz center, float q)
{
    if (stage < kFirstExtraStage) {
        return std::unexpected(Adau1452Error::InvalidParameter);
    }
    return setEqStage(stage, peaking(center, gain, q));
}

std::expected<void, Adau1452Error> Adau1452Driver::setAdaptiveStage(
    std::size_t stage, const Biquad& biquad)
{
    if (stage >= cells::kAdaptiveEq.size()) {
        return std::unexpected(Adau1452Error::InvalidParameter);
    }
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    return safeload(cells::kAdaptiveEq[stage], stageWords(biquad));
}

std::expected<void, Adau1452Error> Adau1452Driver::setBassEnhancer(
    bool on, float intensityScale)
{
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    const float compiled =
        static_cast<float>(
            static_cast<std::int32_t>(cells::kBassEnhancerIntensityValue))
        / 16777216.0F;
    const std::array<std::int32_t, 1> intensity = {
        toFixpoint824(compiled * std::clamp(intensityScale, 0.0F, 2.0F))};
    if (auto sent = safeload(cells::kBassEnhancerIntensity, intensity);
        !sent) {
        return sent;
    }
    // v5 README: BYPASS_ON 0 runs the enhancer, 1 bypasses it.
    const std::array<std::int32_t, 1> bypass = {
        on ? 0 : toFixpoint824(1.0F)};
    return safeload(cells::kBassEnhancerBypass, bypass);
}

std::expected<void, Adau1452Error> Adau1452Driver::setAutoLevelMaxGain(
    float db)
{
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    const std::array<std::int32_t, 1> word = {
        toFixpoint824(std::clamp(db, 0.0F, 24.0F) / kDbPerOctave)};
    return safeload(cells::kAutoLevelMaxGain, word);
}

std::expected<void, Adau1452Error> Adau1452Driver::setStereoMatrix(
    float ll, float lr, float rl, float rr)
{
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    // Cells VOL_<output>_<input>: 00_00, 00_01, 01_00, 01_01.
    const std::array<std::int32_t, 4> words = {
        toFixpoint824(ll), toFixpoint824(lr), toFixpoint824(rl),
        toFixpoint824(rr)};
    return safeload(cells::kStereoMatrix, words);
}

std::expected<void, Adau1452Error> Adau1452Driver::setDucking(float linear)
{
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    return writeStereo(cells::kDuck,
                       toFixpoint824(std::clamp(linear, 0.0F, 1.0F)));
}

std::expected<void, Adau1452Error> Adau1452Driver::setBeepMixLevel(
    float linear)
{
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    // Second cell of each DuckMix: input 1, the beep splitter.
    const std::array<std::uint16_t, 2> beep = {
        static_cast<std::uint16_t>(cells::kDuckMix[0] + 1U),
        static_cast<std::uint16_t>(cells::kDuckMix[1] + 1U)};
    return writeStereo(beep, toFixpoint824(std::clamp(linear, 0.0F, 2.0F)));
}

std::expected<void, Adau1452Error> Adau1452Driver::setTestSignal(
    TestSignal signal)
{
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    // Sources stay silent unless selected: −20 dB tone, noise generator on.
    constexpr float kToneLinear = 0.1F;
    const std::array<std::int32_t, 1> tone = {
        signal == TestSignal::Tone ? toFixpoint824(kToneLinear) : 0};
    const std::array<std::int32_t, 1> noise = {
        signal == TestSignal::PinkNoise ? toFixpoint824(1.0F) : 0};
    const std::array<std::int32_t, 1> index = {
        static_cast<std::int32_t>(signal)};
    if (auto sent = safeload(cells::kTestToneGain, tone); !sent) {
        return sent;
    }
    if (auto sent = safeload(cells::kTestNoiseEnable, noise); !sent) {
        return sent;
    }
    return safeload(cells::kTestSelect, index);
}

std::expected<void, Adau1452Error> Adau1452Driver::setToslinkDelayMs(
    unsigned milliseconds)
{
    if (milliseconds > kMaxToslinkDelayMs) {
        return std::unexpected(Adau1452Error::InvalidParameter);
    }
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    // SIGMASTUDIOTYPE_INTEGER: samples, 48 per ms, at most 7200.
    const auto samples = static_cast<std::int32_t>(
        static_cast<float>(milliseconds) * kSampleRate / 1000.0F);
    return writeStereo(cells::kToslinkDelay, samples);
}

std::expected<void, Adau1452Error> Adau1452Driver::readDb(
    std::span<const std::uint16_t> cells, std::span<float> db)
{
    if (auto ready = ensureReady(); !ready) {
        return ready;
    }
    for (std::size_t i = 0U; i < cells.size(); ++i) {
        const auto raw = readCell(cells[i]);
        if (!raw) {
            return std::unexpected(raw.error());
        }
        db[i] = meterDb(*raw);
    }
    return {};
}

std::expected<core::AudioLevels, Adau1452Error> Adau1452Driver::readLevels()
{
    std::array<float, cells::kLevel.size()> db = {};
    if (auto got = readDb(cells::kLevel, db); !got) {
        return std::unexpected(got.error());
    }
    return core::AudioLevels{db[0], db[1], db[2], db[3], db[4], db[5]};
}

std::expected<VuLevels, Adau1452Error> Adau1452Driver::readVu()
{
    VuLevels db = {};
    if (auto got = readDb(cells::kVu, db); !got) {
        return std::unexpected(got.error());
    }
    return db;
}

std::expected<BandLevels, Adau1452Error> Adau1452Driver::readBands()
{
    BandLevels db = {};
    if (auto got = readDb(cells::kBand, db); !got) {
        return std::unexpected(got.error());
    }
    return db;
}

} // namespace adau1452
