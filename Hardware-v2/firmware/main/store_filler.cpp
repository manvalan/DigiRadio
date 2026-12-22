/**
 * @file    store_filler.cpp
 * @brief   app_main of the one-shot image that fills the Si4684 image store.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * Writes the embedded ROM patch, DAB and FM images to the ESP32's own flash
 * at Si4684ImageStore::kFlashOffset, in the format the certified firmware
 * reads, and nothing else: no companion chip is started, ENABLE_ANALOG stays
 * low, no NVS key or otadata record is written. The image is never confirmed,
 * so its final restart returns to the previous slot (the safe image).
 *
 * @author  Michele Bigi
 * @date    2026-12-22
 */

#include "store_filler.hpp"

#include "board_pins.hpp"
#include "si4684/Si4684EmbeddedImages.hpp"
#include "si4684/Si4684ImageStore.hpp"

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_flash.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <array>
#include <atomic>
#include <cstddef>

namespace store_filler {
namespace {

constexpr char kTag[] = "store_filler";
constexpr std::uint32_t kNetworkWaitMs = 30000U;
constexpr std::uint32_t kNetworkPollMs = 500U;
/** The certified reader calls an image bad unless it is a number of words. */
constexpr std::size_t kImageWordBytes = 4U;

constexpr int kI2cHz = 100000;
constexpr int kI2cTimeoutMs = 50;
constexpr std::uint8_t kBqSysControl = 0x03U;
constexpr std::uint8_t kBqChgConfigMask = 0x10U; // REG03 CHG_CONFIG
constexpr std::uint8_t kBqTimerControl = 0x07U;
constexpr std::uint8_t kBqWatchdogMask = 0x30U;

Report gReport;
/** Publishes gReport.result and gReport.header to the HTTP task. */
std::atomic<Phase> gPhase{Phase::Waiting};
std::atomic<std::uint32_t> gRestartInS{0U};

/**
 * One tick of sleep per chunk read: fillFrom() computes CRCs and programs
 * flash without blocking, and the idle task must still run for the task
 * watchdog.
 */
class YieldingReader final : public core::IFirmwareBlobReader {
public:
    explicit YieldingReader(const core::IFirmwareBlobReader& source)
        : source_(source)
    {
    }
    std::size_t size() const override { return source_.size(); }
    std::size_t read(std::size_t offset,
                     std::span<std::byte> dest) const override
    {
        vTaskDelay(1);
        return source_.read(offset, dest);
    }

private:
    const core::IFirmwareBlobReader& source_;
};

void holdAnalogOff()
{
    const auto pin = static_cast<gpio_num_t>(board::pins::EnableAnalog);
    gpio_set_level(pin, 0);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    gpio_set_level(pin, 0);
}

[[nodiscard]] bool clearBits(i2c_master_dev_handle_t dev, std::uint8_t reg,
                             std::uint8_t mask)
{
    std::uint8_t now = 0U;
    if (i2c_master_transmit_receive(dev, &reg, 1U, &now, 1U, kI2cTimeoutMs)
        != ESP_OK) {
        return false;
    }
    const std::array<std::uint8_t, 2> out = {
        reg, static_cast<std::uint8_t>(now & ~mask)};
    return i2c_master_transmit(dev, out.data(), out.size(), kI2cTimeoutMs)
           == ESP_OK;
}

/**
 * Charging off while the flash is written over Wi-Fi: a weak supply has reset
 * this board during exactly that. BQ25896 registers only, lost at power off;
 * the next image sets its own values.
 */
void stopCharging()
{
    i2c_master_bus_config_t bus = {};
    bus.i2c_port = 0;
    bus.sda_io_num = static_cast<gpio_num_t>(board::pins::I2cSda);
    bus.scl_io_num = static_cast<gpio_num_t>(board::pins::I2cScl);
    bus.clk_source = I2C_CLK_SRC_DEFAULT;
    bus.glitch_ignore_cnt = 7;
    i2c_device_config_t cfg = {};
    cfg.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    cfg.device_address = static_cast<std::uint16_t>(board::pins::Bq25896Addr);
    cfg.scl_speed_hz = kI2cHz;
    i2c_master_bus_handle_t handle = nullptr;
    i2c_master_dev_handle_t charger = nullptr;
    // Watchdog first: its expiry would turn charging back on.
    if (i2c_new_master_bus(&bus, &handle) != ESP_OK
        || i2c_master_bus_add_device(handle, &cfg, &charger) != ESP_OK
        || !clearBits(charger, kBqTimerControl, kBqWatchdogMask)
        || !clearBits(charger, kBqSysControl, kBqChgConfigMask)) {
        ESP_LOGW(kTag, "BQ25896 not reached: charger left as it is");
    }
}

[[nodiscard]] bool usableSize(const core::IFirmwareBlobReader& image)
{
    return image.size() > 0U && image.size() % kImageWordBytes == 0U;
}

/** The store header as it is in flash now; empty when there is none. */
[[nodiscard]] std::optional<core::BlobStoreHeader> headerInFlash()
{
    std::array<std::byte, core::kBlobHeaderSize> raw{};
    if (esp_flash_read(esp_flash_default_chip, raw.data(),
                       si4684::Si4684ImageStore::kFlashOffset, raw.size())
        != ESP_OK) {
        return std::nullopt;
    }
    return core::parseBlobStoreHeader(raw,
                                      si4684::Si4684ImageStore::kCapacity);
}

void finish(Phase phase, const char* result)
{
    gReport.result = result;
    gPhase.store(phase);
    if (phase == Phase::Ready) {
        ESP_LOGI(kTag, "store ready: %s", result);
    } else {
        ESP_LOGE(kTag, "store NOT written: %s", result);
    }
}

/**
 * fillFrom() skips an identical store; otherwise it erases from sector 0 (so
 * the old header goes first), writes the images, writes the header last and
 * reads every image back against its CRC.
 */
void fill()
{
    static const si4684::Si4684EmbeddedImages images;
    static si4684::Si4684ImageStore store;
    const YieldingReader patch(images.romPatch());
    const YieldingReader dab(images.dabFirmware());
    const YieldingReader fm(images.fmFirmware());
    if (!usableSize(patch) || !usableSize(dab) || !usableSize(fm)) {
        finish(Phase::Failed, "bad_image_size");
        return;
    }
    const auto before = headerInFlash();
    gPhase.store(Phase::Writing);
    const bool filled = store.fillFrom(patch, dab, fm);
    const auto after = headerInFlash();
    if (!filled || !after) {
        finish(Phase::Failed, "write_failed");
        return;
    }
    gReport.header = *after;
    for (const core::BlobEntry& entry : after->entries) {
        ESP_LOGI(kTag, "image at 0x%lx: %lu bytes, crc32 %08lx",
                 static_cast<unsigned long>(entry.offset),
                 static_cast<unsigned long>(entry.size),
                 static_cast<unsigned long>(entry.crc32));
    }
    finish(Phase::Ready, before == after ? "already_present" : "written");
}

/** Waits for the home network (not for ever), fills, then restarts. */
void fillTask(void* /*arg*/)
{
    for (std::uint32_t waited = 0U;
         waited < kNetworkWaitMs && !stationHasAddress();
         waited += kNetworkPollMs) {
        vTaskDelay(pdMS_TO_TICKS(kNetworkPollMs));
    }
    quietRadio();
    fill();
    normalRadio();
    for (std::uint32_t left = CONFIG_DIGIRADIO_STORE_FILLER_RESTART_S;
         left > 0U; --left) {
        gRestartInS.store(left);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    ESP_LOGW(kTag, "restarting: unconfirmed, so back to the previous image");
    esp_restart();
}

} // namespace

Report report()
{
    Report out;
    out.phase = gPhase.load();
    // result and header are written before the phase that publishes them.
    if (out.phase == Phase::Ready || out.phase == Phase::Failed) {
        out.result = gReport.result;
        out.header = gReport.header;
    }
    out.restartInS = gRestartInS.load();
    return out;
}

} // namespace store_filler

extern "C" void app_main()
{
    ESP_LOGI(store_filler::kTag, "DigiRadio Si4684 store filler");
    store_filler::holdAnalogOff();
    store_filler::stopCharging();
    store_filler::startNetwork();
    // Priority 1: below Wi-Fi and the web server.
    if (xTaskCreate(store_filler::fillTask, "store_fill", 8192, nullptr, 1,
                    nullptr) != pdPASS) {
        ESP_LOGE(store_filler::kTag, "fill task not created: restarting");
        esp_restart();
    }
}
