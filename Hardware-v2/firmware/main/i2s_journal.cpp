/**
 * @file    i2s_journal.cpp
 * @brief   See i2s_journal.hpp. A few NVS writes per run (one per step).
 */
#include "sdkconfig.h"

#if CONFIG_DIGIRADIO_I2S_TEST

#include "i2s_journal.hpp"

#include "esp_heap_caps.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"

#include <cstdint>
#include <cstdio>

namespace i2s_journal {
namespace {

constexpr const char* kNs = "i2s_prog";
/** NVS strings stop at 4000 bytes; keep the head of the report. */
constexpr std::size_t kPartMax = 3500U;
std::int64_t gStartUs = 0;

[[nodiscard]] bool openRw(nvs_handle_t& h)
{
    return nvs_open(kNs, NVS_READWRITE, &h) == ESP_OK;
}

[[nodiscard]] std::string getStr(nvs_handle_t h, const char* key)
{
    std::size_t len = 0;
    if (nvs_get_str(h, key, nullptr, &len) != ESP_OK || len == 0) {
        return {};
    }
    std::string s(len, '\0');
    if (nvs_get_str(h, key, s.data(), &len) != ESP_OK) {
        return {};
    }
    s.resize(len > 0 ? len - 1 : 0);
    return s;
}

} // namespace

void begin()
{
    gStartUs = esp_timer_get_time();
    nvs_handle_t h = 0;
    if (openRw(h)) {
        (void)nvs_erase_all(h);
        (void)nvs_commit(h);
        nvs_close(h);
    }
    step("inizio");
}

void step(const char* name)
{
    nvs_handle_t h = 0;
    if (!openRw(h)) {
        return;
    }
    char line[200];
    std::snprintf(line, sizeof(line),
                  "[%s] a %lu s dall'inizio della prova; heap libero %u B (minimo %u B), "
                  "stack libero del task %u B",
                  name, static_cast<unsigned long>((esp_timer_get_time() - gStartUs) / 1000000),
                  static_cast<unsigned>(esp_get_free_heap_size()),
                  static_cast<unsigned>(esp_get_minimum_free_heap_size()),
                  static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
    (void)nvs_set_str(h, "step", line);
    (void)nvs_commit(h);
    nvs_close(h);
}

void partial(const std::string& reportSoFar)
{
    nvs_handle_t h = 0;
    if (!openRw(h)) {
        return;
    }
    (void)nvs_set_str(h, "part", reportSoFar.substr(0, kPartMax).c_str());
    (void)nvs_commit(h);
    nvs_close(h);
}

void end()
{
    nvs_handle_t h = 0;
    if (openRw(h)) {
        (void)nvs_erase_all(h);
        (void)nvs_commit(h);
        nvs_close(h);
    }
}

std::string previousRun()
{
    nvs_handle_t h = 0;
    if (nvs_open(kNs, NVS_READONLY, &h) != ESP_OK) {
        return {};
    }
    const std::string last = getStr(h, "step");
    const std::string part = getStr(h, "part");
    nvs_close(h);
    if (last.empty()) {
        return {};
    }
    char why[96];
    std::snprintf(why, sizeof(why), "(motivo del riavvio di questo avvio: %d)\n",
                  static_cast<int>(esp_reset_reason()));
    return "PROVA PRECEDENTE INTERROTTA. Ultimo passo iniziato: " + last + "\n" + why
           + "Risultati registrati fino a lì:\n" + (part.empty() ? "(nessuno)\n" : part);
}

} // namespace i2s_journal

#endif // CONFIG_DIGIRADIO_I2S_TEST
