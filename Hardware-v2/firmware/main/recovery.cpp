/**
 * @file    recovery.cpp
 * @brief   Ways back to the safe (test) image without a cable.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * @author  Michele Bigi
 * @date    2026-12-20
 */

#include "recovery.hpp"

#include "core/Secret.hpp"
#include "core/WifiCredentials.hpp"
#include "core/WifiSsid.hpp"

#include "driver/gpio.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>

namespace recovery {
namespace {

constexpr char kTag[] = "recovery";
constexpr gpio_num_t kBootPin = GPIO_NUM_61; // BOOT1, pressed = low
constexpr std::uint32_t kWindowMs = 5000U;    // time to start pressing
constexpr std::uint32_t kHoldMs = 3000U;      // hold to switch images
constexpr std::uint32_t kPollMs = 20U;

bool pressed()
{
    return gpio_get_level(kBootPin) == 0;
}

// Only the safe build links safe_mode.cpp's access point name format
// "DigiRadio-SAFE-" + "%02X%02X", so it marks a safe image, including those
// flashed before this file existed (7fa360d6 and later). Kept XOR-encoded
// (0x5A) so that this production image does not contain it as well.
constexpr std::array<std::uint8_t, 23> kSafeMarkerXor = {0x1E, 0x33, 0x3D, 0x33, 0x08, 0x3B, 0x3E, 0x33, 0x35, 0x77, 0x09, 0x1B, 0x1C, 0x1F, 0x77, 0x7F, 0x6A, 0x68, 0x02, 0x7F, 0x6A, 0x68, 0x02};
constexpr std::uint8_t kXor = 0x5AU;
constexpr std::size_t kScanLimit = 0x300000U; // app images stay below 3 MB
constexpr std::size_t kChunk = 4096U;

} // namespace

bool isSafeImage(const esp_partition_t* part)
{
    if (part == nullptr || part->type != ESP_PARTITION_TYPE_APP) {
        return false;
    }
    esp_app_desc_t desc = {};
    if (esp_ota_get_partition_description(part, &desc) != ESP_OK) {
        return false;
    }
    constexpr std::size_t markerLen = kSafeMarkerXor.size();
    std::array<char, markerLen> marker = {};
    for (std::size_t i = 0U; i < markerLen; ++i) {
        marker[i] = static_cast<char>(kSafeMarkerXor[i] ^ kXor);
    }
    static std::array<char, kChunk + markerLen> buf;
    const std::size_t limit =
        part->size < kScanLimit ? part->size : kScanLimit;
    std::size_t carry = 0U;
    for (std::size_t off = 0U; off < limit; off += kChunk) {
        const std::size_t n = (limit - off) < kChunk ? (limit - off) : kChunk;
        if (esp_partition_read(part, off, buf.data() + carry, n) != ESP_OK) {
            return false;
        }
        const std::size_t len = carry + n;
        const std::string_view view(buf.data(), len);
        if (view.find(std::string_view(marker.data(), markerLen))
            != std::string_view::npos) {
            return true;
        }
        carry = len < markerLen - 1U ? len : markerLen - 1U;
        std::memmove(buf.data(), buf.data() + len - carry, carry);
    }
    return false;
}

const esp_partition_t* findSafeSlot()
{
    const esp_partition_t* running = esp_ota_get_running_partition();
    for (int i = 0; i < 2; ++i) {
        const esp_partition_t* part = esp_partition_find_first(
            ESP_PARTITION_TYPE_APP,
            static_cast<esp_partition_subtype_t>(
                ESP_PARTITION_SUBTYPE_APP_OTA_MIN + i),
            nullptr);
        if (part != nullptr && part != running && isSafeImage(part)) {
            return part;
        }
    }
    return nullptr;
}

bool restartIntoSafe()
{
    const esp_partition_t* safe = findSafeSlot();
    if (safe == nullptr) {
        ESP_LOGE(kTag, "no safe image in the other slot: staying here");
        return false;
    }
    if (esp_ota_set_boot_partition(safe) != ESP_OK) {
        ESP_LOGE(kTag, "cannot select %s: staying here", safe->label);
        return false;
    }
    ESP_LOGW(kTag, "restarting into the safe image in %s", safe->label);
    vTaskDelay(pdMS_TO_TICKS(300));
    esp_restart();
    return true;
}

bool requestSafeRestart()
{
    const esp_partition_t* safe = findSafeSlot();
    if (safe == nullptr || esp_ota_set_boot_partition(safe) != ESP_OK) {
        return false;
    }
    ESP_LOGW(kTag, "safe image selected in %s: restarting in 1 s",
             safe->label);
    const auto restartLater = [](void*) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        esp_restart();
    };
    if (xTaskCreate(restartLater, "safe_restart", 2048, nullptr, 5, nullptr)
        != pdPASS) {
        esp_restart();
    }
    return true;
}

bool otaTargetIsProtected(const void* partition)
{
    return isSafeImage(static_cast<const esp_partition_t*>(partition));
}

void checkBootButton()
{
    gpio_config_t cfg = {};
    cfg.pin_bit_mask = 1ULL << kBootPin;
    cfg.mode = GPIO_MODE_INPUT;
    cfg.pull_up_en = GPIO_PULLUP_ENABLE;
    cfg.pull_down_en = GPIO_PULLDOWN_DISABLE;
    cfg.intr_type = GPIO_INTR_DISABLE;
    if (gpio_config(&cfg) != ESP_OK) {
        ESP_LOGW(kTag, "BOOT pin not readable: recovery check skipped");
        return;
    }

    std::uint32_t waited = 0U;
    while (waited < kWindowMs && !pressed()) {
        vTaskDelay(pdMS_TO_TICKS(kPollMs));
        waited += kPollMs;
    }
    if (!pressed()) {
        return;
    }

    ESP_LOGW(kTag, "BOOT pressed: keep it held %u ms to restore the safe image",
             static_cast<unsigned>(kHoldMs));
    std::uint32_t held = 0U;
    while (pressed()) {
        vTaskDelay(pdMS_TO_TICKS(kPollMs));
        held += kPollMs;
        if (held >= kHoldMs) {
            (void)restartIntoSafe();
            return;
        }
    }
    ESP_LOGI(kTag, "BOOT released after %u ms: normal start",
             static_cast<unsigned>(held));
}

void adoptSafeModeWifi(core::ISecureStore& store)
{
    if (store.hasWifiCredentials()) {
        return;
    }
    nvs_handle_t h = 0;
    if (nvs_open("safe_wifi", NVS_READONLY, &h) != ESP_OK) {
        return;
    }
    std::array<char, 33> ssid = {};
    std::array<char, 65> pass = {};
    std::size_t ssidLen = ssid.size();
    std::size_t passLen = pass.size();
    const bool ok = nvs_get_str(h, "ssid", ssid.data(), &ssidLen) == ESP_OK
                    && nvs_get_str(h, "pass", pass.data(), &passLen) == ESP_OK;
    nvs_close(h);
    if (!ok || !core::WifiSsid::isValid(ssid.data())
        || !core::WifiCredentials::isPasswordValid(pass.data())) {
        return;
    }
    const core::WifiCredentials creds(core::WifiSsid(ssid.data()),
                                      core::Secret(std::string(pass.data())));
    if (store.saveWifiCredentials(creds)) {
        ESP_LOGI(kTag, "home Wi-Fi taken from the safe image: %s", ssid.data());
    } else {
        ESP_LOGW(kTag, "could not store the safe image's Wi-Fi");
    }
    pass.fill('\0');
}

} // namespace recovery
