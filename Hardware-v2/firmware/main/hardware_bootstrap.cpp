/**
 * @file    hardware_bootstrap.cpp
 * @brief   HardwareBootstrap for the v2 board.
 *
 * Same interface as the v1 bootstrap (Software/main/hardware_bootstrap.hpp);
 * the chips and their order differ.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * @author  Michele Bigi
 * @date    2026-10-31
 */

#include "hardware_bootstrap.hpp"

#include "adau1452/Adau1452Driver.hpp"
#include "adau1452/Adau1452Dsp.hpp"
#include "adau1452/Adau1452Eeprom.hpp"
#include "adau1452/Adau1452Images.hpp"
#include "adau1452/Adau1452Store.hpp"
#include "audio/AudioService.hpp"
#include "audio/PresetService.hpp"
#include "board_pins.hpp"
#include "board_v2.hpp"
#include "power_monitor.hpp"
#include "bt1035/Bt1035Driver.hpp"
#include "core/DeviceIdentity.hpp"
#include "driver/i2c_master.h"
#include "eeprom24aa/Eeprom24aa.hpp"
#include "eeprom24aa/EepromAudioPresetStore.hpp"
#include "secure_store/NvsAudioPresetStore.hpp"
#include "secure_store/NvsAudioProfileStore.hpp"
#include "si4684/Si4684Band.hpp"
#include "si4684/Si4684Driver.hpp"
#include "si4684/Si4684EmbeddedImages.hpp"
#include "si4684/Si4684Tuner.hpp"

#include "driver/spi_master.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <optional>
#include <cstdio>
#include <cstring>
#include "nvs.h"
#include <sys/stat.h>
#include "driver/gpio.h"
#include "esp_rom_sys.h"
#include "driver/pulse_cnt.h"
#include <algorithm>
#include <cmath>
#include "driver/i2s_std.h"
#include "esp_flash.h"
#include "esp_flash_spi_init.h"
#include "esp_partition.h"
#include "esp_littlefs.h"
#include "adau1452/Adau1452Images.hpp"
#include <span>
#include <vector>

namespace hardware {

namespace {
constexpr char kTag[] = "hw_boot";

#if !CONFIG_SI4684_EMBEDDED_IMAGES
#error "v2 streams the Si4684 patch from the app and fills U7 from its images"
#endif
si4684::Si4684EmbeddedImages gImages;
si4684::Si4684Driver gSi4684(
    si4684::Si4684Pins{
        .spiHost = SPI2_HOST,
        .csGpio = board::pins::Si4684Cs,
        .misoGpio = board::pins::SpiMiso,
        .mosiGpio = board::pins::SpiMosi,
        .sclkGpio = board::pins::SpiSclk,
        .rstbGpio = board::pins::Si4684Rstb,
        .intbGpio = board::pins::Si4684Intb,
        .sharedBus = true,
    },
    gImages.romPatch(),
    gImages.dabFirmware(),
    gImages.fmFirmware());
si4684::Si4684Tuner gSi4684Tuner(gSi4684);

/** U7 is a 2 MB W25Q16JW; each image is under 512 KiB + 32 KiB. */
constexpr si4684::Si4684NvLayout kNvLayout{.dabOffset = 0x000000U,
                                           .fmOffset = 0x100000U};
const char* gNvFlashState = "unknown";

adau1452::store::ProgramSource gDspProgram;
adau1452::Adau1452Driver gAdau1452(
    adau1452::Adau1452Pins{
        .spiHost = SPI2_HOST,
        .csGpio = board::pins::AdauCs,
        .resetGpio = board::pins::AdauReset,
        .selfBootGpio = board::pins::AdauSelfBoot,
    },
    gDspProgram);
adau1452::Adau1452Dsp gAdau1452Dsp(gAdau1452);
secure_store::NvsAudioProfileStore gAudioStore;
audio::AudioService gAudioService(gAdau1452Dsp, &gAudioStore);
secure_store::NvsAudioPresetStore gPresetNvs;
std::optional<eeprom24aa::Eeprom24aa> gPresetEeprom;
std::optional<eeprom24aa::EepromAudioPresetStore> gPresetBackup;
std::optional<audio::PresetService> gPresets;

bt1035::Bt1035Driver gBt1058(
    bt1035::Bt1035Pins{
        .uartTx = board::pins::BtUartTx,
        .uartRx = board::pins::BtUartRx,
        .resetGpio = board::pins::BtReset,
        .sysCtlGpio = board::pins::BtSysCtrl,
        .ctsGpio = -1,
        .rtsGpio = -1,
        .bt1058 = true,
    });

core::DeviceIdentity gDeviceIdentity = core::DeviceIdentity::unknown();
std::optional<std::uint8_t> gFmAntCapCalibration;
std::optional<std::uint8_t> gDabAntCapCalibration;
bool gReady = false;

/**
 * @brief    makeEeprom — construct a transient EEPROM handle onto the
 *           I2C bus. The 24AA025E64 keeps its factory EUI-64 at 0xF8-0xFF, so the
 *           driver's 0xFA read returns its last six bytes: still unique.
 */
[[nodiscard]] eeprom24aa::Eeprom24aa makeEeprom()
{
    return eeprom24aa::Eeprom24aa(
        board_v2::i2cBus(),
        static_cast<std::uint8_t>(board::pins::EepromAddr));
}

/**
 * @brief    applyBt1035PostBootSetup — device name + auto-reconnect, run
 *           once after any successful BT1058 boot (first attempt or a
 *           later background retry).
 */
void applyBt1035PostBootSetup()
{
    if (auto nameResult = gBt1058.setDeviceName(gDeviceIdentity.bluetoothName());
        !nameResult) {
        ESP_LOGW(kTag, "BT1058 device name set failed");
    }
    if (auto reconnectResult = gBt1058.setAutoReconnect(3U); !reconnectResult) {
        ESP_LOGW(kTag, "BT1058 auto-reconnect set failed");
    }
}

/**
 * @brief    bt1035RetryTask — keep retrying Bt1035Driver::boot() in the
 *           background after the initial boot() attempt fails.
 *
 * @dname    bt1035RetryTask
 * @pubstate loops gBt1058.boot() with no artificial delay between
 *           attempts — each call already blocks for tens of seconds
 *           (kBootBannerWaitMs's banner wait, times kBootAttempts), so no
 *           extra backoff is added on top. Exits once boot() succeeds.
 *
 * Why: BT1058 boot failure has been observed to be intermittent on
 * identical, correctly-wired, correctly-powered hardware — the same
 * physical module has booted successfully and failed silently across
 * different attempts in the same session, with the crystal oscillator
 * inside the (sealed, non-serviceable) module the leading suspect. Since
 * the fault clears on a later attempt rather than needing repair, retrying
 * indefinitely in the background turns a permanent-until-manual-reboot
 * failure into a bounded, self-recovering delay.
 *
 * @author   Michele Bigi
 * @date     2026-08-21
 */
namespace {
// Writing U14 and U7 busy-waits for seconds on end: give the task
// watchdog a long timeout while it runs, then put 5 s back.
void wdtLong(bool on)
{
    const esp_task_wdt_config_t cfg = {
        .timeout_ms = on ? 120000U : static_cast<std::uint32_t>(CONFIG_ESP_TASK_WDT_TIMEOUT_S) * 1000U,
        .idle_core_mask = (1U << CONFIG_FREERTOS_NUMBER_OF_CORES) - 1U,
        .trigger_panic = true,
    };
    (void)esp_task_wdt_reconfigure(&cfg);
}

// Boot progress kept in NVS: readable after a watchdog reset and rollback.
void bootStepImpl(const char* what)
{
    nvs_handle_t h;
    if (nvs_open("diag", NVS_READWRITE, &h) == ESP_OK) {
        char v[64];
        std::snprintf(v, sizeof(v), "%lu ms: %s",
                      static_cast<unsigned long>(pdTICKS_TO_MS(xTaskGetTickCount())), what);
        (void)nvs_set_str(h, "bootstep", v);
        (void)nvs_commit(h);
        nvs_close(h);
    }
}
}  // namespace

/**
 * @brief    bringUpDsp — run the DSP, writing its EEPROM first if needed.
 *
 * Failure is reported, not fatal: the web server and OTA must stay reachable
 * on a board whose DSP program is missing or broken.
 */
void bringUpDsp()
{
    board_v2::applyBoardQuirks();
    // An uploaded program is a deliberate choice: it wins over the EEPROM.
    const bool useUpload = adau1452::store::hasProgram();
    if (auto first = gAdau1452.boot(useUpload); !first) {
        ESP_LOGE(kTag, "ADAU1452 boot failed: error %d",
                 static_cast<int>(first.error()));
    }
#if CONFIG_DIGIRADIO_DUMP_DSP_EEPROM
    if (!adau1452::dumpSelfBootEeprom(gAdau1452,
                                      CONFIG_DIGIRADIO_DUMP_DSP_EEPROM_BYTES)) {
        ESP_LOGE(kTag, "EEPROM dump failed");
    }
    (void)gAdau1452.boot(useUpload);
    return; // never rewrite the EEPROM being read
#endif
    bootStepImpl("ADAU1452 booted");
    if (useUpload) {
        return;
    }
    bootStepImpl("U14 sync start");
    wdtLong(true);
    const std::vector<std::uint8_t> uploaded =
        adau1452::store::loadEepromImage();
    const std::span<const std::uint8_t> image =
        uploaded.empty() ? adau1452::selfBootImage()
                         : std::span<const std::uint8_t>(uploaded);
    const adau1452::EepromSync sync =
        adau1452::syncSelfBootEeprom(gAdau1452, image);
    wdtLong(false);
    ESP_LOGI(kTag, "ADAU1452 EEPROM sync: %d", static_cast<int>(sync));
    bootStepImpl("U14 sync done");
    if (sync == adau1452::EepromSync::UpToDate
        || sync == adau1452::EepromSync::NoImage
        || sync == adau1452::EepromSync::NoWriter) {
        return;
    }
    // The writer program replaced the audio program: start over.
    if (auto again = gAdau1452.boot(); !again) {
        ESP_LOGE(kTag, "ADAU1452 boot after EEPROM write failed: error %d",
                 static_cast<int>(again.error()));
    }
}

/**
 * @brief    bringUpNvFlash — make U7 hold the images, boot from it if it does.
 *
 * On any failure the driver keeps streaming the images from the app.
 */
void bringUpNvFlash(std::uint8_t ibias, std::uint8_t ctun, std::uint32_t freqHz)
{
    bootStepImpl("U7 sync start");
    gNvFlashState = "writing";
    wdtLong(true);
    const auto synced = gSi4684.syncNvFlash(hardware::kNvLayout, ibias, ctun, freqHz);
    wdtLong(false);
    bootStepImpl("U7 sync done");
    if (!synced) {
        ESP_LOGE(kTag, "Si4684 flash sync failed: error %d — using HOST_LOAD",
                 static_cast<int>(synced.error()));
        gNvFlashState = "missing";
        return;
    }
    if (*synced) {
        ESP_LOGI(kTag, "Si4684 flash written");
    }
    gSi4684.bootFromNvFlash(kNvLayout);
    gNvFlashState = "ready";
}

void bt1035RetryTask(void* /*arg*/)
{
    ESP_LOGW(kTag, "BT1058 background retry started");
    while (true) {
        if (auto result = gBt1058.boot(); result) {
            applyBt1035PostBootSetup();
            ESP_LOGI(kTag, "BT1058 background retry succeeded");
            break;
        }
        ESP_LOGW(kTag, "BT1058 background retry attempt failed, trying again");
        // A failure that returns at once (UART or GPIO setup) would spin
        // this loop, starve the idle task and fire the task watchdog every
        // few seconds: always yield between attempts.
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
    vTaskDelete(nullptr);
}
} // namespace

std::expected<void, HardwareBootError> HardwareBootstrap::boot()
{
    if (gReady) {
        return {};
    }

    bootStepImpl("boot start");
    if (!board_v2::enableAnalog() || !board_v2::initBuses()) {
        return std::unexpected(HardwareBootError::Adau1701BootFailed);
    }
    // Before anything slow: the BQ25896 starts at 2048 mA.
    power_monitor::limitCharging();

    // First on the shared SPI bus: until its slave port is in SPI mode the
    // ADAU1452 would take the Si4684 traffic for I2C.
    bringUpDsp();

    eeprom24aa::Eeprom24aa eeprom = makeEeprom();

    // Until tools/si4684_xtal_calibration.py has run on this board: nominal
    // frequency and no added CTUN, since C139/C140 already load the crystal.
    // The v1 trim (19199750 Hz) belongs to that board's crystal and 15 pF caps.
    std::uint8_t xtalIbias = 72U;
    std::uint8_t xtalCtun = 0U;
    std::uint32_t xtalFreqHz = 19200000U;
    if (auto xtal = eeprom.readXtalCalibration(); xtal) {
        if (*xtal) {
            xtalIbias = (*xtal)->ibias;
            xtalCtun = (*xtal)->ctun;
            xtalFreqHz = (*xtal)->xtalFreqHz;
            ESP_LOGI(kTag,
                     "Xtal calibration loaded: ibias=%u ctun=%u "
                     "xtal_freq_hz=%lu",
                     static_cast<unsigned>(xtalIbias),
                     static_cast<unsigned>(xtalCtun),
                     static_cast<unsigned long>(xtalFreqHz));
        } else {
            ESP_LOGI(kTag,
                     "Xtal not calibrated — using compiled-in defaults");
        }
    } else {
        ESP_LOGW(kTag, "Xtal calibration read failed — using compiled-in "
                       "defaults");
    }

    bootStepImpl("before U7");
    bringUpNvFlash(xtalIbias, xtalCtun, xtalFreqHz);
    bootStepImpl("Si4684 boot start");

    if (auto tunerResult = gSi4684.boot(si4684::Si4684Band::Dab, xtalIbias,
                                        xtalCtun, xtalFreqHz);
        !tunerResult) {
        ESP_LOGE(kTag, "Si4684 boot failed: error %d", static_cast<int>(tunerResult.error()));
        return std::unexpected(HardwareBootError::Si4684BootFailed);
    }

    if (auto identity = eeprom.readDeviceIdentity(); identity) {
        gDeviceIdentity = std::move(*identity);
        ESP_LOGI(kTag, "unit serial %.*s",
                 static_cast<int>(gDeviceIdentity.serialNumber().size()),
                 gDeviceIdentity.serialNumber().data());
    } else {
        gDeviceIdentity = core::DeviceIdentity::unknown();
        ESP_LOGW(kTag, "EUI-48 read failed — using fallback identity");
    }

    if (auto antCap = eeprom.readFmAntCap(); antCap) {
        gFmAntCapCalibration = *antCap;
        if (gFmAntCapCalibration) {
            ESP_LOGI(kTag, "FM ANTCAP calibration loaded: %u",
                     static_cast<unsigned>(*gFmAntCapCalibration));
        } else {
            ESP_LOGI(kTag, "FM ANTCAP not calibrated — using chip auto-tune");
        }
    } else {
        ESP_LOGW(kTag, "FM ANTCAP calibration read failed — using chip "
                       "auto-tune");
    }

    if (auto antCap = eeprom.readDabAntCap(); antCap) {
        gDabAntCapCalibration = *antCap;
        if (gDabAntCapCalibration) {
            ESP_LOGI(kTag, "DAB ANTCAP calibration loaded: %u",
                     static_cast<unsigned>(*gDabAntCapCalibration));
        } else {
            ESP_LOGI(kTag, "DAB ANTCAP not calibrated — using chip auto-tune");
        }
    } else {
        ESP_LOGW(kTag, "DAB ANTCAP calibration read failed — using chip "
                       "auto-tune");
    }

    // Only fall back to the hardcoded radio-first mix (Si4684 open, ESP32
    // muted) when NO saved profile was restored (2026-08-24 fix): this used
    // to run unconditionally, silently discarding the user's saved
    // mixer/master-volume settings on every single boot regardless of
    // whether loadAndApply() actually found something in NVS.
    const auto audioResult = gAudioService.loadAndApply();
    if (!audioResult) {
        ESP_LOGW(kTag, "ADAU1452 profile apply failed");
    } else if (!*audioResult) {
        if (auto radioMix = gAudioService.applyRadioFirstMix(false);
            !radioMix) {
            ESP_LOGW(kTag, "ADAU1452 radio-first mix failed");
        } else {
            ESP_LOGI(kTag, "ADAU1452 Si4684 input routed (radio-first mix, "
                           "no saved profile)");
        }
    }

    if (!gPresets) {
        gPresetEeprom.emplace(makeEeprom());
        gPresetBackup.emplace(*gPresetEeprom);
        gPresets.emplace(gAudioService, &gPresetNvs, &*gPresetBackup);
        (void)gPresets->load();
        gAudioService.setSourceListener(&*gPresets);
    }

    // Do not block Wi-Fi/HTTP on BT1058 UART bring-up (~25 s per attempt,
    // intermittent silence). The retry task owns boot(); SoftAP setup must
    // not call setEnabled() on the net thread before the web server starts.
    if (gBt1058.isBooted()) {
        applyBt1035PostBootSetup();
    } else if (xTaskCreate(bt1035RetryTask, "bt1035_retry", 4096, nullptr, 3,
                           nullptr)
               != pdPASS) {
        ESP_LOGW(kTag, "BT1058 background retry task create failed");
    } else {
        ESP_LOGW(kTag, "BT1058 boot deferred to background");
    }

    gReady = true;
    bootStepImpl("companion chips ready");
    ESP_LOGI(kTag, "companion chips ready");
    return {};
}

const char* HardwareBootstrap::imageStoreState() noexcept
{
    return gNvFlashState;
}

si4684::Si4684Tuner& HardwareBootstrap::si4684Tuner()
{
    return gSi4684Tuner;
}

audio::AudioService& HardwareBootstrap::audioService()
{
    return gAudioService;
}

audio::PresetService* HardwareBootstrap::presetService() noexcept
{
    return gPresets ? &*gPresets : nullptr;
}

core::CompanionChipStatus HardwareBootstrap::companionChipStatus() noexcept
{
    return core::CompanionChipStatus{
        .si4684Ready = gSi4684.isBooted(),
        .adau1701Ready = gAdau1452.isBooted(),
        .bt1035Ready = gBt1058.isBooted(),
    };
}

bt1035::Bt1035Driver& HardwareBootstrap::bt1035Driver()
{
    return gBt1058;
}

const core::DeviceIdentity& HardwareBootstrap::deviceIdentity() noexcept
{
    return gDeviceIdentity;
}

std::optional<std::uint8_t> HardwareBootstrap::fmAntCapCalibration() noexcept
{
    return gFmAntCapCalibration;
}

bool HardwareBootstrap::saveFmAntCapCalibration(std::uint8_t antCap)
{
    eeprom24aa::Eeprom24aa eeprom = makeEeprom();
    if (auto written = eeprom.writeFmAntCap(antCap); !written) {
        ESP_LOGW(kTag, "FM ANTCAP calibration write failed");
        return false;
    }
    gFmAntCapCalibration = antCap;
    ESP_LOGI(kTag, "FM ANTCAP calibration saved: %u",
             static_cast<unsigned>(antCap));
    return true;
}

std::optional<std::uint8_t> HardwareBootstrap::dabAntCapCalibration() noexcept
{
    return gDabAntCapCalibration;
}

bool HardwareBootstrap::saveDabAntCapCalibration(std::uint8_t antCap)
{
    eeprom24aa::Eeprom24aa eeprom = makeEeprom();
    if (auto written = eeprom.writeDabAntCap(antCap); !written) {
        ESP_LOGW(kTag, "DAB ANTCAP calibration write failed");
        return false;
    }
    gDabAntCapCalibration = antCap;
    ESP_LOGI(kTag, "DAB ANTCAP calibration saved: %u",
             static_cast<unsigned>(antCap));
    return true;
}

bool HardwareBootstrap::saveXtalCalibration(std::uint8_t ibias,
                                            std::uint8_t ctun,
                                            std::uint32_t xtalFreqHz)
{
    eeprom24aa::Eeprom24aa eeprom = makeEeprom();
    const eeprom24aa::XtalCalibration calibration{
        .ibias = ibias, .ctun = ctun, .xtalFreqHz = xtalFreqHz};
    if (auto written = eeprom.writeXtalCalibration(calibration); !written) {
        ESP_LOGW(kTag, "Xtal calibration write failed");
        return false;
    }
    ESP_LOGI(kTag,
             "Xtal calibration saved: ibias=%u ctun=%u xtal_freq_hz=%lu",
             static_cast<unsigned>(ibias), static_cast<unsigned>(ctun),
             static_cast<unsigned long>(xtalFreqHz));
    return true;
}

} // namespace hardware

adau1452::Adau1452Driver& board_v2::dsp() noexcept
{
    return hardware::gAdau1452;
}

adau1452::Adau1452Dsp& board_v2::audioDsp() noexcept
{
    return hardware::gAdau1452Dsp;
}

si4684::Si4684Driver& board_v2::si4684() noexcept
{
    return hardware::gSi4684;
}

std::string board_v2::si4684SelfTest(bool syncFlash, std::uint8_t ctunArg)
{
    using hardware::gSi4684;
    std::string log;
    char line[160];
    const auto intb = static_cast<gpio_num_t>(board::pins::Si4684Intb);
    if (!board_v2::initBuses()) {
        return "SPI/I2C init failed\n";
    }
    std::uint8_t ibias = 72U;
    std::uint8_t ctun = ctunArg;
    std::uint32_t freq = 19200000U;
    const auto t0 = xTaskGetTickCount();
    if (auto r = gSi4684.boot(si4684::Si4684Band::Dab, ibias, ctun, freq); !r) {
        std::snprintf(line, sizeof(line), "HOST_LOAD boot (DAB, ctun %u) FAILED: error %d (see /api/log)\n",
                      static_cast<unsigned>(ctun), static_cast<int>(r.error()));
        return log + line;
    }
    std::snprintf(line, sizeof(line), "HOST_LOAD boot (DAB) ok in %lu ms\n",
                  static_cast<unsigned long>(pdTICKS_TO_MS(xTaskGetTickCount() - t0)));
    log += line;
    if (auto info = gSi4684.getPartInfo(); info) {
        std::snprintf(line, sizeof(line),
                      "part: Si%u, image %u.%u.%u, svn %lu\n",
                      static_cast<unsigned>(info->chipId),
                      static_cast<unsigned>(info->firmwareMajor),
                      static_cast<unsigned>(info->firmwareMinor),
                      static_cast<unsigned>(info->firmwareBuild),
                      static_cast<unsigned long>(info->svnId));
        log += line;
    } else {
        log += "GET_PART_INFO failed\n";
    }
    if (auto st = gSi4684.getSysState(); st) {
        std::snprintf(line, sizeof(line), "sys state: image 0x%02X\n",
                      static_cast<unsigned>(st->imageType));
        log += line;
    }
    // INTB (GPIO16): idle high through the pull-up; with CTSIEN it goes low
    // once the next command completes.
    const int before = gpio_get_level(intb);
    const bool setOk = gSi4684.setProperty(0x0000U, 0x0080U).has_value();
    vTaskDelay(pdMS_TO_TICKS(5));
    const int after = gpio_get_level(intb);
    (void)gSi4684.setProperty(0x0000U, 0x0000U);
    std::snprintf(line, sizeof(line),
                  "INTB GPIO16: before=%d, with CTSIEN=%d (%s) -> %s\n", before,
                  after, setOk ? "set ok" : "set failed",
                  (before == 1 && after == 0) ? "OK" : "CHECK");
    log += line;

    if (syncFlash) {
        const auto t1 = xTaskGetTickCount();
        const auto synced = gSi4684.syncNvFlash(hardware::kNvLayout, ibias, ctun, freq);
        if (!synced) {
            std::snprintf(line, sizeof(line), "U7 sync FAILED: error %d\n",
                          static_cast<int>(synced.error()));
            return log + line;
        }
        std::snprintf(line, sizeof(line), "U7 %s in %lu ms\n",
                      *synced ? "written and verified" : "already matched (CRC32)",
                      static_cast<unsigned long>(
                          pdTICKS_TO_MS(xTaskGetTickCount() - t1)));
        log += line;
        gSi4684.bootFromNvFlash(hardware::kNvLayout);
        const auto t2 = xTaskGetTickCount();
        if (auto r = gSi4684.boot(si4684::Si4684Band::Dab, ibias, ctun, freq); !r) {
            std::snprintf(line, sizeof(line), "FLASH_LOAD boot FAILED: error %d\n",
                          static_cast<int>(r.error()));
            return log + line;
        }
        std::snprintf(line, sizeof(line), "FLASH_LOAD boot (DAB from U7) ok in %lu ms\n",
                      static_cast<unsigned long>(
                          pdTICKS_TO_MS(xTaskGetTickCount() - t2)));
        log += line;
        if (auto r = gSi4684.boot(si4684::Si4684Band::Fm, ibias, ctun, freq); r) {
            log += "FLASH_LOAD boot (FM from U7) ok\n";
        } else {
            std::snprintf(line, sizeof(line), "FLASH_LOAD boot (FM) FAILED: error %d\n",
                          static_cast<int>(r.error()));
            log += line;
        }
    }
    // Leave it in reset: quiet until the full start-up.
    gpio_set_level(static_cast<gpio_num_t>(board::pins::Si4684Rstb), 0);
    log += "Si4684 back in reset\n";
    return log;
}

extern const std::uint8_t kAdauProgramStart[] asm("_binary_adau1452_program_bin_start");
extern const std::uint8_t kAdauProgramEnd[] asm("_binary_adau1452_program_bin_end");

namespace {
bool writeAndVerify(const char* path, const core::IFirmwareBlobReader& blob,
                    std::string& log)
{
    char line[160];
    std::FILE* f = std::fopen(path, "wb");
    if (f == nullptr) {
        std::snprintf(line, sizeof(line), "%s: open failed\n", path);
        log += line;
        return false;
    }
    std::array<std::byte, 4096> buf{};
    std::size_t off = 0;
    bool ok = true;
    while (off < blob.size()) {
        const std::size_t n = blob.read(off, buf);
        if (n == 0 || std::fwrite(buf.data(), 1, n, f) != n) {
            ok = false;
            break;
        }
        off += n;
    }
    std::fclose(f);
    // Read back and compare.
    std::array<std::byte, 4096> back{};
    f = std::fopen(path, "rb");
    off = 0;
    while (ok && f != nullptr && off < blob.size()) {
        const std::size_t n = blob.read(off, buf);
        if (std::fread(back.data(), 1, n, f) != n
            || std::memcmp(back.data(), buf.data(), n) != 0) {
            ok = false;
        }
        off += n;
    }
    if (f != nullptr) {
        std::fclose(f);
    }
    std::snprintf(line, sizeof(line), "%s: %u bytes %s\n", path,
                  static_cast<unsigned>(blob.size()),
                  ok ? "written and verified" : "FAILED");
    log += line;
    return ok;
}

class SpanReader final : public core::IFirmwareBlobReader {
public:
    explicit SpanReader(std::span<const std::uint8_t> d) : d_(d) {}
    std::size_t size() const override { return d_.size(); }
    std::size_t read(std::size_t offset, std::span<std::byte> dest) const override
    {
        if (offset >= d_.size()) {
            return 0;
        }
        const std::size_t n = std::min(dest.size(), d_.size() - offset);
        std::memcpy(dest.data(), d_.data() + offset, n);
        return n;
    }

private:
    std::span<const std::uint8_t> d_;
};

esp_flash_t* gU3 = nullptr;
bool gStorageMounted = false;
} // namespace

namespace {
// Persistent trace of the storage preparation: survives a power cycle.
void fsStep(const char* what)
{
    nvs_handle_t h;
    if (nvs_open("diag", NVS_READWRITE, &h) == ESP_OK) {
        char v[64];
        std::snprintf(v, sizeof(v), "%lu ms: %s",
                      static_cast<unsigned long>(pdTICKS_TO_MS(xTaskGetTickCount())), what);
        (void)nvs_set_str(h, "fsstep", v);
        (void)nvs_commit(h);
        nvs_close(h);
    }
}
}  // namespace

namespace {
// Mount LittleFS on [offset, offset+size) of a flash chip and copy the
// Si4684 and ADAU1452 images into it.
std::string mountAndFill(esp_flash_t* chip, std::uint32_t offset, std::uint32_t size,
                         std::string log)
{
    char line[160];
    if (!gStorageMounted) {
        const esp_partition_t* part = nullptr;
        if (const esp_err_t e = esp_partition_register_external(
                chip, offset, size, "storage", ESP_PARTITION_TYPE_DATA,
                ESP_PARTITION_SUBTYPE_DATA_LITTLEFS, &part);
            e != ESP_OK) {
            std::snprintf(line, sizeof(line), "partition failed: %s\n", esp_err_to_name(e));
            return log + line;
        }
        ESP_LOGI("storage", "step: partition registered, mounting");
        fsStep("partition registered, mounting");
        esp_vfs_littlefs_conf_t conf = {};
        conf.base_path = "/storage";
        conf.partition = part;
        conf.format_if_mount_failed = true;
        const auto t0 = xTaskGetTickCount();
        if (const esp_err_t e = esp_vfs_littlefs_register(&conf); e != ESP_OK) {
            std::snprintf(line, sizeof(line), "LittleFS mount failed: %s\n", esp_err_to_name(e));
            return log + line;
        }
        gStorageMounted = true;
        std::snprintf(line, sizeof(line), "LittleFS mounted at /storage (%lu ms)\n",
                      static_cast<unsigned long>(pdTICKS_TO_MS(xTaskGetTickCount() - t0)));
        log += line;
    }
    (void)mkdir("/storage/si4684", 0775);
    (void)mkdir("/storage/adau1452", 0775);
    bool ok = writeAndVerify("/storage/si4684/patch.bin", hardware::gImages.romPatch(), log);
    ok &= writeAndVerify("/storage/si4684/dab.bin", hardware::gImages.dabFirmware(), log);
    ok &= writeAndVerify("/storage/si4684/fm.bin", hardware::gImages.fmFirmware(), log);
    const SpanReader program(std::span<const std::uint8_t>(
        kAdauProgramStart, static_cast<std::size_t>(kAdauProgramEnd - kAdauProgramStart)));
    ok &= writeAndVerify("/storage/adau1452/program.bin", program, log);
    const SpanReader selfboot(adau1452::selfBootImage());
    ok &= writeAndVerify("/storage/adau1452/selfboot.bin", selfboot, log);
    std::size_t total = 0;
    std::size_t used = 0;
    if (esp_littlefs_info("storage", &total, &used) == ESP_OK) {
        std::snprintf(line, sizeof(line), "volume: %u KB used of %u KB\n",
                      static_cast<unsigned>(used / 1024U),
                      static_cast<unsigned>(total / 1024U));
        log += line;
    }
    log += ok ? "ALL OK\n" : "SOME FILES FAILED\n";
    fsStep("done");
    return log;
}

// Boards whose U3 is dead keep the volume in the module's own 16 MB flash,
// in space the partition table leaves free: after the Si4684 image store
// (0x860000, 2 MB) and the DAB slides (0xA60000, 1 MB), up to the end.
constexpr std::uint32_t kInternalFsOffset = 0xB60000U;
constexpr std::uint32_t kInternalFsSize = 0x1000000U - kInternalFsOffset;
}  // namespace

std::string board_v2::prepareStorage()
{
    std::string log;
    char line[160];
    if (gU3 == nullptr) {
        for (const int pin : {board::pins::ExtFlashCs, board::pins::ExtFlashSclk,
                              board::pins::ExtFlashMosi, board::pins::ExtFlashMiso}) {
            gpio_reset_pin(static_cast<gpio_num_t>(pin));  // MTDO/MTCK: leave JTAG
        }
        ESP_LOGI("storage", "step: pins released");
        fsStep("pins released");
        {
            // Bit-banged JEDEC ID and status before handing U3 to esp_flash:
            // a chip that answers FF (or 00) makes esp_flash wait on the busy
            // bit forever, and that spin trips the task watchdog.
            const auto cs = static_cast<gpio_num_t>(board::pins::ExtFlashCs);
            const auto sck = static_cast<gpio_num_t>(board::pins::ExtFlashSclk);
            const auto mosi = static_cast<gpio_num_t>(board::pins::ExtFlashMosi);
            const auto miso = static_cast<gpio_num_t>(board::pins::ExtFlashMiso);
            gpio_set_level(cs, 1);
            gpio_set_direction(cs, GPIO_MODE_OUTPUT);
            gpio_set_level(sck, 0);
            gpio_set_direction(sck, GPIO_MODE_OUTPUT);
            gpio_set_direction(mosi, GPIO_MODE_OUTPUT);
            gpio_set_direction(miso, GPIO_MODE_INPUT);
            auto xfer = [&](std::uint8_t out) {
                std::uint8_t in = 0;
                for (int bit = 7; bit >= 0; --bit) {
                    gpio_set_level(mosi, (out >> bit) & 1U);
                    esp_rom_delay_us(2);
                    gpio_set_level(sck, 1);
                    in = static_cast<std::uint8_t>((in << 1) | gpio_get_level(miso));
                    esp_rom_delay_us(2);
                    gpio_set_level(sck, 0);
                }
                return in;
            };
            esp_rom_delay_us(50);
            gpio_set_level(cs, 0);
            (void)xfer(0xAB);  // release from deep power-down
            gpio_set_level(cs, 1);
            esp_rom_delay_us(50);
            std::uint8_t id[3] = {};
            gpio_set_level(cs, 0);
            (void)xfer(0x9F);
            for (auto& b : id) {
                b = xfer(0x00);
            }
            gpio_set_level(cs, 1);
            esp_rom_delay_us(5);
            std::uint8_t sr = 0xFF;
            for (int i = 0; i < 50; ++i) {  // up to ~0.5 s for a pending erase
                gpio_set_level(cs, 0);
                (void)xfer(0x05);
                sr = xfer(0x00);
                gpio_set_level(cs, 1);
                if ((sr & 0x01U) == 0U) {
                    break;
                }
                vTaskDelay(pdMS_TO_TICKS(10));
            }
            for (const int pin : {board::pins::ExtFlashCs, board::pins::ExtFlashSclk,
                                  board::pins::ExtFlashMosi, board::pins::ExtFlashMiso}) {
                gpio_reset_pin(static_cast<gpio_num_t>(pin));
            }
            std::snprintf(line, sizeof(line), "U3 precheck: JEDEC %02X %02X %02X, SR1 %02X\n",
                          id[0], id[1], id[2], sr);
            log += line;
            const bool blank = (id[0] == 0xFF && id[1] == 0xFF && id[2] == 0xFF)
                               || (id[0] == 0x00 && id[1] == 0x00 && id[2] == 0x00);
            if (blank || (sr & 0x01U) != 0U) {
                fsStep("U3 precheck failed, using internal flash");
                log += blank ? "U3 does not answer" : "U3 stays busy";
                std::snprintf(line, sizeof(line),
                              ": volume in the ESP32 flash at 0x%06lX, %lu KB\n",
                              static_cast<unsigned long>(kInternalFsOffset),
                              static_cast<unsigned long>(kInternalFsSize / 1024U));
                log += line;
                return mountAndFill(esp_flash_default_chip, kInternalFsOffset,
                                    kInternalFsSize, log);
            }
            fsStep("U3 precheck ok");
        }
        spi_bus_config_t bus = {};
        bus.mosi_io_num = board::pins::ExtFlashMosi;
        bus.miso_io_num = board::pins::ExtFlashMiso;
        bus.sclk_io_num = board::pins::ExtFlashSclk;
        bus.quadwp_io_num = -1;
        bus.quadhd_io_num = -1;
        if (const esp_err_t e = spi_bus_initialize(SPI3_HOST, &bus, SPI_DMA_CH_AUTO);
            e != ESP_OK && e != ESP_ERR_INVALID_STATE) {
            std::snprintf(line, sizeof(line), "SPI3 init failed: %s\n", esp_err_to_name(e));
            return line;
        }
        ESP_LOGI("storage", "step: SPI3 bus ready");
        fsStep("SPI3 bus ready");
        esp_flash_spi_device_config_t dev = {};
        dev.host_id = SPI3_HOST;
        dev.cs_io_num = board::pins::ExtFlashCs;
        dev.io_mode = SPI_FLASH_SLOWRD;
        esp_err_t e = ESP_FAIL;
        for (const int mhz : {10, 5, 1}) {
            dev.freq_mhz = mhz;
            esp_flash_t* chip = nullptr;
            ESP_LOGI("storage", "step: add flash @%d MHz", mhz);
            fsStep(mhz == 10 ? "add flash 10 MHz" : mhz == 5 ? "add flash 5 MHz" : "add flash 1 MHz");
            e = spi_bus_add_flash_device(&chip, &dev);
            if (e != ESP_OK) {
                std::snprintf(line, sizeof(line), "add flash @%d MHz: %s\n", mhz,
                              esp_err_to_name(e));
                log += line;
                continue;
            }
            ESP_LOGI("storage", "step: esp_flash_init");
            fsStep("esp_flash_init start");
            e = esp_flash_init(chip);
            ESP_LOGI("storage", "step: esp_flash_init -> %s", esp_err_to_name(e));
            fsStep(e == ESP_OK ? "esp_flash_init ok" : "esp_flash_init failed");
            std::snprintf(line, sizeof(line), "esp_flash_init @%d MHz: %s\n", mhz,
                          esp_err_to_name(e));
            log += line;
            if (e == ESP_OK) {
                gU3 = chip;
                break;
            }
            (void)spi_bus_remove_flash_device(chip);
        }
        if (gU3 == nullptr) {
            fsStep("U3 not found, stopped");
            return log;
        }
    }
    std::uint32_t id = 0;
    std::uint32_t size = 0;
    (void)esp_flash_read_id(gU3, &id);
    (void)esp_flash_get_size(gU3, &size);
    std::snprintf(line, sizeof(line), "U3 JEDEC %06lX, %lu bytes\n",
                  static_cast<unsigned long>(id), static_cast<unsigned long>(size));
    log += line;

    return mountAndFill(gU3, 0, size, log);
}

namespace {
/** Rising edges on a pin in 5 ms, as Hz (PCNT, up to ~6 MHz). */
long edgesHz(int pin)
{
    pcnt_unit_config_t ucfg = {};
    ucfg.low_limit = -1;
    ucfg.high_limit = 32000;
    pcnt_unit_handle_t unit = nullptr;
    if (pcnt_new_unit(&ucfg, &unit) != ESP_OK) {
        return -1;
    }
    pcnt_chan_config_t ccfg = {};
    ccfg.edge_gpio_num = pin;
    ccfg.level_gpio_num = -1;
    pcnt_channel_handle_t ch = nullptr;
    long hz = -1;
    if (pcnt_new_channel(unit, &ccfg, &ch) == ESP_OK) {
        (void)pcnt_channel_set_edge_action(ch, PCNT_CHANNEL_EDGE_ACTION_INCREASE,
                                           PCNT_CHANNEL_EDGE_ACTION_HOLD);
        (void)pcnt_unit_enable(unit);
        (void)pcnt_unit_clear_count(unit);
        (void)pcnt_unit_start(unit);
        esp_rom_delay_us(5000);
        (void)pcnt_unit_stop(unit);
        int count = 0;
        (void)pcnt_unit_get_count(unit, &count);
        hz = static_cast<long>(count) * 200;
        (void)pcnt_unit_disable(unit);
        (void)pcnt_del_channel(ch);
    }
    (void)pcnt_del_unit(unit);
    return hz;
}

/** Capture ~100 ms of SDATA_OUT1 (GPIO42) as I2S slave; RMS and frequency. */
std::string captureEsp32Tap(const char* label)
{
    char line[200];
    i2s_chan_handle_t rx = nullptr;
    i2s_chan_config_t chanCfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_SLAVE);
    if (i2s_new_channel(&chanCfg, nullptr, &rx) != ESP_OK) {
        return std::string(label) + " I2S RX: new_channel failed\n";
    }
    i2s_std_config_t cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(48000),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT,
                                                        I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = static_cast<gpio_num_t>(board::pins::I2sBclk),
            .ws = static_cast<gpio_num_t>(board::pins::I2sWs),
            .dout = I2S_GPIO_UNUSED,
            .din = static_cast<gpio_num_t>(board::pins::I2sDin),
            .invert_flags = {.mclk_inv = false, .bclk_inv = false, .ws_inv = false},
        },
    };
    // Slave: IDF wants MCLK = 8 x BCLK = 24.576 MHz, and XTAL (40 MHz, the
    // S31 default) is not twice that. APLL is.
    cfg.clk_cfg.clk_src = I2S_CLK_SRC_APLL;
    if (i2s_channel_init_std_mode(rx, &cfg) != ESP_OK || i2s_channel_enable(rx) != ESP_OK) {
        i2s_del_channel(rx);
        return std::string(label) + " I2S RX: init/enable failed\n";
    }
    constexpr std::size_t kFrames = 4800;
    std::vector<std::int32_t> buf(kFrames * 2);
    std::size_t got = 0;
    // Drop the first DMA buffers, then read 100 ms.
    (void)i2s_channel_read(rx, buf.data(), buf.size() * 4, &got, 200);
    got = 0;
    const esp_err_t e = i2s_channel_read(rx, buf.data(), buf.size() * 4, &got, 500);
    i2s_channel_disable(rx);
    i2s_del_channel(rx);
    const std::size_t frames = got / 8;
    if (e != ESP_OK || frames == 0) {
        std::snprintf(line, sizeof(line), "%s I2S RX: no data (%s, %u bytes) - no BCLK/LRCLK?\n",
                      label, esp_err_to_name(e), static_cast<unsigned>(got));
        return line;
    }
    double sum[2] = {0, 0};
    std::int32_t peak[2] = {0, 0};
    unsigned crossings = 0;
    for (std::size_t f = 0; f < frames; ++f) {
        for (int c = 0; c < 2; ++c) {
            const std::int32_t v = buf[f * 2 + c];
            sum[c] += static_cast<double>(v) * v;
            const std::int32_t a = v < 0 ? -(v + 1) : v;
            peak[c] = std::max(peak[c], a);
        }
        if (f > 0 && ((buf[f * 2] >= 0) != (buf[(f - 1) * 2] >= 0))) {
            ++crossings;
        }
    }
    std::string raw;
    if (std::strncmp(label, "tone", 4) == 0) {
        raw = "  raw L/R:";
        for (std::size_t f = 0; f < 12 && f < frames; ++f) {
            char w[24];
            std::snprintf(w, sizeof(w), " %08lx/%08lx", static_cast<unsigned long>(buf[f * 2]),
                          static_cast<unsigned long>(buf[f * 2 + 1]));
            raw += w;
            if (f % 4 == 3) raw += "\n          ";
        }
        raw += "\n";
    }
    auto db = [](double ms) {
        const double rms = std::sqrt(ms) / 2147483648.0;
        return rms > 0 ? 20.0 * std::log10(rms) : -200.0;
    };
    const double seconds = static_cast<double>(frames) / 48000.0;
    std::snprintf(line, sizeof(line),
                  "%s ESP32 tap: %u frames, L %.1f dBFS R %.1f dBFS, peak L %08lx R %08lx, ~%.0f Hz\n",
                  label, static_cast<unsigned>(frames), db(sum[0] / frames), db(sum[1] / frames),
                  static_cast<unsigned long>(peak[0]), static_cast<unsigned long>(peak[1]),
                  crossings / 2.0 / seconds);
    return line + raw;
}
} // namespace

std::string board_v2::dspSelfTest()
{
    using hardware::gAdau1452;
    std::string log;
    char line[200];
    if (!board_v2::initBuses()) {
        return "SPI/I2C init failed\n";
    }
    const auto t0 = xTaskGetTickCount();
    // true: skip self boot, download the embedded v5 program over SPI.
    board_v2::applyBoardQuirks();
    if (auto r = gAdau1452.boot(true); !r) {
        std::snprintf(line, sizeof(line), "SPI download FAILED: error %d (see /api/log)\n",
                      static_cast<int>(r.error()));
        return line;
    }
    std::snprintf(line, sizeof(line), "SPI download ok in %lu ms (EEPROM untouched)\n",
                  static_cast<unsigned long>(pdTICKS_TO_MS(xTaskGetTickCount() - t0)));
    log += line;
    if (auto core = gAdau1452.readRegister(0xF405U); core) {  // CORE_STATUS
        std::snprintf(line, sizeof(line), "CORE_STATUS 0x%04x (1 or 3 = running)\n",
                      static_cast<unsigned>(*core));
        log += line;
    }
    if (auto pll = gAdau1452.readRegister(0xF004U); pll) {  // PLL_LOCK
        std::snprintf(line, sizeof(line), "PLL_LOCK 0x%04x (1 = locked)\n",
                      static_cast<unsigned>(*pll));
        log += line;
    }
    (void)gAdau1452.setMuted(true);
    auto meters = [&](const char* label) {
        vTaskDelay(pdMS_TO_TICKS(600));
        if (auto vu = gAdau1452.readVu(); vu) {
            std::snprintf(line, sizeof(line),
                          "%s VU dB: %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f\n", label,
                          (*vu)[0], (*vu)[1], (*vu)[2], (*vu)[3], (*vu)[4], (*vu)[5],
                          (*vu)[6], (*vu)[7], (*vu)[8], (*vu)[9]);
        } else {
            std::snprintf(line, sizeof(line), "%s VU read failed: %d\n", label,
                          static_cast<int>(vu.error()));
        }
        log += line;
    };
    meters("silence");
    {
        // Expected: BCLK 3072000 Hz on GPIO46, LRCLK 48000 Hz on GPIO47.
        std::snprintf(line, sizeof(line),
                      "clocks: GPIO46 %ld Hz, GPIO47 %ld Hz, GPIO42 (data, muted) %ld Hz\n",
                      edgesHz(board::pins::I2sBclk), edgesHz(board::pins::I2sWs),
                      edgesHz(board::pins::I2sDin));
        log += line;
    }
    // batch2 has no DAC: the outputs only reach BT1058, ESP32 and TOSLINK.
    (void)gAdau1452.setMuted(false);
    log += captureEsp32Tap("silence");
    if (auto t = gAdau1452.setTestSignal(adau1452::TestSignal::Tone); !t) {
        std::snprintf(line, sizeof(line), "test tone FAILED: error %d\n", static_cast<int>(t.error()));
        log += line;
    } else {
        meters("tone   ");
        std::snprintf(line, sizeof(line), "GPIO42 (data, tone) %ld edges/s\n",
                      edgesHz(board::pins::I2sDin));
        log += line;
        log += captureEsp32Tap("tone   ");
    }
    if (gAdau1452.setTestSignal(adau1452::TestSignal::PinkNoise)) {
        meters("noise  ");
        log += captureEsp32Tap("noise  ");
    }
    (void)gAdau1452.setTestSignal(adau1452::TestSignal::Off);
    meters("off    ");
    log += captureEsp32Tap("off    ");
    (void)gAdau1452.setMuted(true);
    log += "tone off, outputs muted again; ADAU left running\n";
    return log;
}

std::string board_v2::u7Probe(std::uint16_t nvClockKHz)
{
    if (!board_v2::initBuses()) {
        return "SPI/I2C init failed\n";
    }
    // Same crystal values as si4684SelfTest() in the safe image.
    return hardware::gSi4684.probeNvFlash(72U, 0U, 19200000U, nvClockKHz);
}

std::string board_v2::u7Hold(std::uint32_t holdMs)
{
    if (!board_v2::initBuses()) {
        return "SPI/I2C init failed\n";
    }
    return hardware::gSi4684.holdPatched(72U, 0U, 19200000U, holdMs);
}

std::string board_v2::eepromProbe()
{
    if (!board_v2::initBuses()) {
        return "SPI/I2C init failed\n";
    }
    board_v2::applyBoardQuirks();
    return adau1452::probeSelfBootEeprom(hardware::gAdau1452);
}

std::string board_v2::si4684FmTest()
{
    using hardware::gSi4684;
    char line[160];
    if (!board_v2::initBuses()) {
        return "SPI/I2C init failed\n";
    }
    std::string log;
    const auto t0 = xTaskGetTickCount();
    if (auto r = gSi4684.boot(si4684::Si4684Band::Fm, 72U, 0U, 19200000U); !r) {
        std::snprintf(line, sizeof(line), "HOST_LOAD boot (FM) FAILED: error %d\n",
                      static_cast<int>(r.error()));
        log += line;
    } else {
        std::snprintf(line, sizeof(line), "HOST_LOAD boot (FM) ok in %lu ms\n",
                      static_cast<unsigned long>(pdTICKS_TO_MS(xTaskGetTickCount() - t0)));
        log += line;
        if (auto info = gSi4684.getPartInfo(); info) {
            std::snprintf(line, sizeof(line), "part: Si%u, image %u.%u.%u\n",
                          static_cast<unsigned>(info->chipId),
                          static_cast<unsigned>(info->firmwareMajor),
                          static_cast<unsigned>(info->firmwareMinor),
                          static_cast<unsigned>(info->firmwareBuild));
            log += line;
        }
    }
    gpio_set_level(static_cast<gpio_num_t>(board::pins::Si4684Rstb), 0);
    return log;
}

std::string board_v2::eepromWrite()
{
    if (!board_v2::initBuses()) {
        return "SPI/I2C init failed\n";
    }
    board_v2::applyBoardQuirks();
    adau1452::forgetWrittenEepromImage();
    const adau1452::EepromSync r =
        adau1452::syncSelfBootEeprom(hardware::gAdau1452, adau1452::selfBootImage());
    char line[96];
    std::snprintf(line, sizeof(line), "EEPROM sync result %d (%s)\n", static_cast<int>(r),
                  r == adau1452::EepromSync::Written    ? "written and verified"
                  : r == adau1452::EepromSync::UpToDate ? "already up to date"
                                                        : "FAILED");
    return line;
}

bool board_v2::espI2sDisabled()
{
    nvs_handle_t h = 0;
    std::uint8_t off = 0;
    if (nvs_open("board", NVS_READONLY, &h) == ESP_OK) {
        (void)nvs_get_u8(h, "esp_i2s_off", &off);
        nvs_close(h);
    }
    return off != 0;
}

bool board_v2::setEspI2sDisabled(bool off)
{
    nvs_handle_t h = 0;
    if (nvs_open("board", NVS_READWRITE, &h) != ESP_OK) {
        return false;
    }
    const bool ok = nvs_set_u8(h, "esp_i2s_off", off ? 1U : 0U) == ESP_OK && nvs_commit(h) == ESP_OK;
    nvs_close(h);
    return ok;
}

namespace {
/** Line-test image: run the ESP32 I2S lines even with the board option on. */
bool gIgnoreEspI2sOption = false;
} // namespace

void board_v2::ignoreEspI2sOption(bool ignore)
{
    gIgnoreEspI2sOption = ignore;
}

bool board_v2::espI2sLinkOff()
{
    return board_v2::espI2sDisabled() && !gIgnoreEspI2sOption;
}

void board_v2::applyBoardQuirks()
{
    // SERIAL_BYTE_5_0 (SDATA_OUT1): 0x9000 master -> 0x2400 slave on the
    // OUT1 clock pins, which are then inputs (datasheet Table 49).
    constexpr std::uint16_t kSerialByte5_0 = 0xF214;
    constexpr std::uint16_t kOut1Slave = 0x2400;
    if (board_v2::espI2sLinkOff()) {
        ESP_LOGW("board", "ESP32 I2S link off on this board: SDATA_OUT1 runs as a slave");
        hardware::gAdau1452.setRegisterOverride(kSerialByte5_0, kOut1Slave);
    } else {
        hardware::gAdau1452.setRegisterOverride(0U, 0U);
    }
}

void board_v2::bootStep(const char* what)
{
    hardware::bootStepImpl(what);
}
