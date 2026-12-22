/**
 * @file    crash_record.cpp
 * @brief   See crash_record.hpp. The panic hook is a link-time wrap of
 *          esp_panic_handler (main/CMakeLists.txt, test image only).
 */
#include "sdkconfig.h"

#if CONFIG_DIGIRADIO_I2S_TEST

#include "crash_record.hpp"

#include "esp_attr.h"
#include "esp_private/panic_internal.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"

#include <cstdint>
#include <cstdio>

extern "C" void __real_esp_panic_handler(panic_info_t* info);
extern "C" void __wrap_esp_panic_handler(panic_info_t* info);

namespace crash_record {
namespace {

constexpr std::uint32_t kMagic = 0x12C5A1E5U;
constexpr int kTextLen = 48;
constexpr int kHeartbeatUs = 250000;

/** Kept in RTC memory by a panic, a watchdog or a software reset; garbage
 *  after a power loss (then the magic pair does not match). */
struct Record {
    std::uint32_t magic;
    std::uint32_t notMagic;
    std::uint32_t armed;
    std::uint32_t panicked;
    std::uint32_t taskWdt;
    std::uint32_t aliveMs;
    std::uint32_t panicMs;
    std::uintptr_t addr;
    char step[kTextLen];
    char reason[kTextLen];
    char task[kTextLen];
};

RTC_NOINIT_ATTR Record gRec;
esp_timer_handle_t gBeat = nullptr;

[[nodiscard]] bool valid()
{
    return gRec.magic == kMagic && gRec.notMagic == ~kMagic;
}

/** Copy without library calls: also runs inside the panic handler. */
IRAM_ATTR void copyText(char* dst, const char* src)
{
    int i = 0;
    for (; src != nullptr && i < kTextLen - 1 && src[i] != '\0'; ++i) {
        dst[i] = src[i];
    }
    dst[i] = '\0';
}

IRAM_ATTR std::uint32_t nowMs()
{
    return static_cast<std::uint32_t>(esp_timer_get_time() / 1000);
}

void beat(void* /*arg*/)
{
    gRec.aliveMs = nowMs();
}

[[nodiscard]] std::string describe()
{
    char t[420];
    if (gRec.panicked != 0U) {
        std::snprintf(t, sizeof(t),
                      "MISURATO: panic \"%s\" all'indirizzo 0x%08lx nel task \"%s\", %lu ms "
                      "dall'avvio%s, durante il passo [%s].\n",
                      gRec.reason, static_cast<unsigned long>(gRec.addr), gRec.task,
                      static_cast<unsigned long>(gRec.panicMs),
                      gRec.taskWdt != 0U ? " (preceduto dal watchdog dei task)" : "", gRec.step);
    } else {
        std::snprintf(t, sizeof(t),
                      "MISURATO: nessun panic e nessun watchdog registrati; ultimo segno di vita "
                      "%lu ms dall'avvio, durante il passo [%s].\nDEDOTTO: reset senza panic, "
                      "cioè calo di tensione (brownout) o reset esterno.\n",
                      static_cast<unsigned long>(gRec.aliveMs), gRec.step);
    }
    return t;
}

void saveToNvs(const std::string& text)
{
    nvs_handle_t h = 0;
    if (nvs_open("i2s_prog", NVS_READWRITE, &h) == ESP_OK) {
        (void)nvs_set_str(h, "crash", text.c_str());
        (void)nvs_commit(h);
        nvs_close(h);
    }
}

} // namespace

void takeOverAtBoot()
{
    if (valid() && gRec.armed != 0U) {
        saveToNvs(describe());
    }
    gRec = Record{};
}

void arm()
{
    gRec = Record{};
    gRec.magic = kMagic;
    gRec.notMagic = ~kMagic;
    gRec.armed = 1U;
    gRec.aliveMs = nowMs();
    const esp_timer_create_args_t args = {
        .callback = &beat,
        .arg = nullptr,
        .dispatch_method = ESP_TIMER_TASK,
        .name = "i2s_beat",
        .skip_unhandled_events = true,
    };
    if (gBeat == nullptr && esp_timer_create(&args, &gBeat) != ESP_OK) {
        gBeat = nullptr;
    }
    if (gBeat != nullptr) {
        (void)esp_timer_start_periodic(gBeat, kHeartbeatUs);
    }
}

void step(const char* name)
{
    copyText(gRec.step, name);
    gRec.aliveMs = nowMs();
}

void disarm()
{
    if (gBeat != nullptr) {
        (void)esp_timer_stop(gBeat);
    }
    gRec.armed = 0U;
}

} // namespace crash_record

/** Called from the task watchdog interrupt before its panic. */
extern "C" IRAM_ATTR void esp_task_wdt_isr_user_handler(void)
{
    crash_record::gRec.taskWdt = 1U;
}

extern "C" IRAM_ATTR void __wrap_esp_panic_handler(panic_info_t* info)
{
    using crash_record::gRec;
    if (gRec.armed != 0U && gRec.panicked == 0U) {
        gRec.panicked = 1U;
        gRec.panicMs = crash_record::nowMs();
        gRec.addr = reinterpret_cast<std::uintptr_t>(info->addr);
        crash_record::copyText(gRec.reason, info->reason);
        TaskHandle_t self = xTaskGetCurrentTaskHandle();
        crash_record::copyText(gRec.task, self != nullptr ? pcTaskGetName(self) : "?");
    }
    __real_esp_panic_handler(info);
}

#endif // CONFIG_DIGIRADIO_I2S_TEST
