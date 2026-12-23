/**
 * @file    power_trace.cpp
 * @brief   See power_trace.hpp. NVS is written only at a new minimum at
 *          least kNewMinMv lower, at a step change, or every kKeepS seconds:
 *          a few tens of writes per run, not one a second.
 */
#include "sdkconfig.h"

#if CONFIG_DIGIRADIO_I2S_TEST

#include "power_trace.hpp"

#include "power_monitor.hpp"

#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <mutex>

namespace power_trace {
namespace {

constexpr const char* kNs = "i2s_prog";  // erased with the journal
constexpr const char* kKey = "power";
constexpr int kPeriodMs = 1000;
constexpr int kNewMinMv = 50;
constexpr int kKeepS = 10;
constexpr int kStopWaitMs = 3000;
constexpr int kNoValue = 99999;

// BQ25896 ADC fields (ds 9.5: REG0E, REG0F, REG11, REG12).
constexpr int kVOffsetMv = 2304;   // BATV and SYSV
constexpr int kVLsbMv = 20;
constexpr int kVbusOffsetMv = 2600;
constexpr int kVbusLsbMv = 100;
constexpr int kIchgLsbMa = 50;
constexpr std::uint8_t kField7 = 0x7FU;
constexpr std::uint8_t kTopBit = 0x80U;
// Indexes in ChargerAdcRegs (REG0B first).
constexpr int kR0B = 0;
constexpr int kR0C = 1;
constexpr int kR0E = 3;
constexpr int kR0F = 4;
constexpr int kR11 = 6;
constexpr int kR12 = 7;

struct Sample {
    bool ok = false;
    std::uint8_t status = 0U;
    std::uint8_t fault = 0U;
    bool therm = false;
    bool vbusGood = false;
    int vbatMv = 0;
    int vsysMv = 0;
    int vbusMv = 0;
    int ichgMa = 0;
};

struct Trace {
    std::mutex lock;
    char step[32] = "inizio";
    int minVsys = kNoValue;
    char minVsysStep[32] = "";
    int minVbus = kNoValue;
    char minVbusStep[32] = "";
    std::uint8_t faultsSeen = 0U;
    unsigned samples = 0U;
    unsigned failed = 0U;
    Sample last;
    int storedVsys = kNoValue;
    int storedVbus = kNoValue;
    std::int64_t storedUs = 0;
    std::int64_t startUs = 0;
};

Trace gT;
std::atomic<bool> gRun{false};
std::atomic<bool> gStopped{true};

[[nodiscard]] Sample read()
{
    power_monitor::ChargerAdcRegs r{};
    Sample s;
    s.ok = power_monitor::chargerAdcSnapshot(r);
    if (!s.ok) {
        return s;
    }
    s.status = r[kR0B];
    s.fault = r[kR0C];
    s.therm = (r[kR0E] & kTopBit) != 0U;
    s.vbatMv = kVOffsetMv + kVLsbMv * (r[kR0E] & kField7);
    s.vsysMv = kVOffsetMv + kVLsbMv * (r[kR0F] & kField7);
    s.vbusGood = (r[kR11] & kTopBit) != 0U;
    s.vbusMv = kVbusOffsetMv + kVbusLsbMv * (r[kR11] & kField7);
    s.ichgMa = kIchgLsbMa * (r[kR12] & kField7);
    return s;
}

[[nodiscard]] std::string text(const Sample& s)
{
    if (!s.ok) {
        return "BQ25896 non risponde\n";
    }
    char t[240];
    std::snprintf(t, sizeof(t),
                  "VBUS %d mV (%s), VSYS %d mV, VBAT %d mV (senza batteria non conta), "
                  "carica %d mA; REG0B 0x%02X, REG0C 0x%02X (guasti), regolazione "
                  "termica %s\n",
                  s.vbusMv, s.vbusGood ? "presente" : "ASSENTE", s.vsysMv, s.vbatMv, s.ichgMa,
                  s.status, s.fault, s.therm ? "SI" : "no");
    return t;
}

/** Caller holds gT.lock. */
[[nodiscard]] std::string summaryLocked()
{
    char t[360];
    std::snprintf(t, sizeof(t),
                  "alimentazione (BQ25896, 1 campione al secondo, %u campioni, %u non letti): "
                  "VSYS minima %d mV al passo [%s], VBUS minima %d mV al passo [%s], guasti "
                  "visti REG0C 0x%02X; passo in corso [%s] a %lld s\nultimo campione: ",
                  gT.samples, gT.failed, gT.minVsys == kNoValue ? 0 : gT.minVsys,
                  gT.minVsysStep, gT.minVbus == kNoValue ? 0 : gT.minVbus, gT.minVbusStep,
                  gT.faultsSeen, gT.step,
                  static_cast<long long>((esp_timer_get_time() - gT.startUs) / 1000000));
    return t + text(gT.last);
}

void store(const std::string& value)
{
    nvs_handle_t h = 0;
    if (nvs_open(kNs, NVS_READWRITE, &h) != ESP_OK) {
        return;
    }
    (void)nvs_set_str(h, kKey, value.c_str());
    (void)nvs_commit(h);
    nvs_close(h);
}

/** Caller holds gT.lock. True when the trace should go to NVS now. */
[[nodiscard]] bool noteLocked(const Sample& s)
{
    gT.last = s;
    if (!s.ok) {
        ++gT.failed;
        return false;
    }
    ++gT.samples;
    const auto faults = static_cast<std::uint8_t>(gT.faultsSeen | s.fault);
    const bool newFault = faults != gT.faultsSeen;
    gT.faultsSeen = faults;
    if (s.vsysMv < gT.minVsys) {
        gT.minVsys = s.vsysMv;
        std::snprintf(gT.minVsysStep, sizeof(gT.minVsysStep), "%s", gT.step);
    }
    const int vbus = s.vbusGood ? s.vbusMv : 0;
    if (vbus < gT.minVbus) {
        gT.minVbus = vbus;
        std::snprintf(gT.minVbusStep, sizeof(gT.minVbusStep), "%s", gT.step);
    }
    const bool lower = gT.minVsys <= gT.storedVsys - kNewMinMv
                       || gT.minVbus <= gT.storedVbus - kNewMinMv;
    const bool old = esp_timer_get_time() - gT.storedUs >= kKeepS * 1000000LL;
    return lower || old || newFault;
}

/** Caller holds gT.lock. */
[[nodiscard]] std::string markStoredLocked()
{
    gT.storedVsys = gT.minVsys;
    gT.storedVbus = gT.minVbus;
    gT.storedUs = esp_timer_get_time();
    return summaryLocked();
}

void sampler(void* /*arg*/)
{
    while (gRun.load()) {
        const Sample s = read();
        std::string toStore;
        {
            const std::lock_guard<std::mutex> g(gT.lock);
            if (noteLocked(s)) {
                toStore = markStoredLocked();
            }
        }
        if (!toStore.empty()) {
            store(toStore);
        }
        vTaskDelay(pdMS_TO_TICKS(kPeriodMs));
    }
    gStopped = true;
    vTaskDelete(nullptr);
}

} // namespace

std::string now()
{
    return text(read());
}

void begin()
{
    {
        const std::lock_guard<std::mutex> g(gT.lock);
        std::snprintf(gT.step, sizeof(gT.step), "%s", "inizio");
        gT.minVsys = kNoValue;
        gT.minVbus = kNoValue;
        gT.minVsysStep[0] = '\0';
        gT.minVbusStep[0] = '\0';
        gT.faultsSeen = 0U;
        gT.samples = 0U;
        gT.failed = 0U;
        gT.last = Sample{};
        gT.storedVsys = kNoValue;
        gT.storedVbus = kNoValue;
        gT.storedUs = 0;
        gT.startUs = esp_timer_get_time();
    }
    gRun = true;
    gStopped = false;
    if (xTaskCreate(&sampler, "pwr_trace", 4096, nullptr, 3, nullptr) != pdPASS) {
        gRun = false;
        gStopped = true;
    }
}

void step(const char* name)
{
    std::string toStore;
    {
        const std::lock_guard<std::mutex> g(gT.lock);
        std::snprintf(gT.step, sizeof(gT.step), "%s", name);
        if (gRun.load()) {
            toStore = markStoredLocked();
        }
    }
    if (!toStore.empty()) {
        store(toStore);
    }
}

std::string end()
{
    gRun = false;
    for (int waited = 0; waited < kStopWaitMs && !gStopped.load(); waited += kPeriodMs / 10) {
        vTaskDelay(pdMS_TO_TICKS(kPeriodMs / 10));
    }
    const std::lock_guard<std::mutex> g(gT.lock);
    return summaryLocked();
}

std::string previous()
{
    nvs_handle_t h = 0;
    if (nvs_open(kNs, NVS_READONLY, &h) != ESP_OK) {
        return {};
    }
    std::size_t len = 0;
    std::string s;
    if (nvs_get_str(h, kKey, nullptr, &len) == ESP_OK && len > 1) {
        s.resize(len);
        if (nvs_get_str(h, kKey, s.data(), &len) == ESP_OK) {
            s.resize(len - 1);
        } else {
            s.clear();
        }
    }
    nvs_close(h);
    return s.empty() ? s : "MISURATO (ultimo salvataggio prima del reset): " + s;
}

} // namespace power_trace

#endif // CONFIG_DIGIRADIO_I2S_TEST
