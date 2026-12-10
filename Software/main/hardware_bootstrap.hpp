/**
 * @file    hardware_bootstrap.hpp
 * @brief   Boot Si4684 and ADAU1701 companion chips at application start.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * @author  Michele Bigi
 * @date    2026-07-06
 */
#pragma once

#include "core/CompanionChipStatus.hpp"
#include "core/DeviceIdentity.hpp"
#include "core/IDsp.hpp"

#include "bt1035/Bt1035Driver.hpp"

#include <cstdint>
#include <expected>
#include <optional>

namespace audio {
class AudioService;
class PresetService;
} // namespace audio

namespace si4684 {
class Si4684Tuner;
} // namespace si4684

namespace hardware {

/**
 * @brief    HardwareBootError — companion-chip boot failure causes.
 *
 * @dname    HardwareBootError
 * @return   n/a (type)
 * @pubstate n/a
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
enum class HardwareBootError {
    Si4684BootFailed,
    Adau1701BootFailed,
    Bt1035BootFailed,
};

/**
 * @brief    HardwareBootstrap — orchestrates Si4684 then ADAU1701 bring-up.
 *
 * @dname    HardwareBootstrap
 * @return   n/a (type)
 * @pubstate Owns static driver instances for the process lifetime. Must be
 *           called once from app_main before network start.
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
class HardwareBootstrap {
public:
    /**
     * @brief    boot — load Si4684 DAB image then replay ADAU1701 program.
     *
     * @dname    boot
     * @return   Ok on success, or HardwareBootError.
     * @pubstate constructs static Si4684, ADAU1701, and BT1035 drivers on first call.
     *
     * Fail-closed: callers must not start Wi-Fi when this returns an error.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] static std::expected<void, HardwareBootError> boot();

    /**
     * @brief    si4684Tuner — borrow the Si4684 ITuner adapter after boot.
     *
     * @dname    si4684Tuner
     * @return   Reference to the static Si4684Tuner instance.
     * @pubstate reads static storage initialised by boot().
     *
     * Valid only after a successful boot() call in the same process.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] static si4684::Si4684Tuner& si4684Tuner();

    /**
     * @brief    audioService — borrow the audio orchestration service after boot.
     *
     * @dname    audioService
     * @return   Reference to the static AudioService instance.
     * @pubstate reads static storage initialised by boot().
     *
     * Valid only after a successful boot() call in the same process.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] static audio::AudioService& audioService();

    /**
     * @brief    dsp — borrow the ADAU1701 behind the AudioService.
     *
     * For writes that must not touch the stored audio profile (night
     * mode's EQ), so the profile keeps the user's own EQ.
     *
     * @dname    dsp
     * @return   Reference to the static IDsp instance.
     * @pubstate reads static storage initialised by boot().
     *
     * @author   Michele Bigi
     * @date     2026-12-10
     */
    [[nodiscard]] static core::IDsp& dsp();

    /**
     * @brief    presetService — borrow the audio preset service after boot.
     *
     * @dname    presetService
     * @return   The static PresetService, or nullptr before a successful
     *           boot().
     * @pubstate reads static storage initialised by boot().
     *
     * @author   Michele Bigi
     * @date     2026-10-27
     */
    [[nodiscard]] static audio::PresetService* presetService() noexcept;

    /**
     * @brief    companionChipStatus — snapshot of companion-chip boot flags.
     *
     * @dname    companionChipStatus
     * @return   Ready flags for Si4684, ADAU1701, BT1035.
     * @pubstate reads static driver isBooted() after boot().
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] static core::CompanionChipStatus companionChipStatus() noexcept;

    /**
     * @brief    bt1035Driver — borrow the BT1035 driver after boot.
     *
     * @dname    bt1035Driver
     * @return   Reference to the static Bt1035Driver instance.
     * @pubstate reads static storage initialised by boot().
     *
     * Valid only after a successful boot() call in the same process.
     *
     * @author   Michele Bigi
     * @date     2026-07-06
     */
    [[nodiscard]] static bt1035::Bt1035Driver& bt1035Driver();

    /**
     * @brief    deviceIdentity — per-board identity from the 24AA025E48 EUI-48.
     *
     * @dname    deviceIdentity
     * @return   Reference to identity loaded during boot().
     * @pubstate reads gDeviceIdentity after boot(); unknown() on EEPROM failure.
     *
     * @author   Michele Bigi
     * @date     2026-07-07
     */
    [[nodiscard]] static const core::DeviceIdentity& deviceIdentity() noexcept;

    /**
     * @brief    fmAntCapCalibration — saved FM antenna calibration, if any.
     *
     * @dname    fmAntCapCalibration
     * @return   Calibrated ANTCAP (0-128) read from the 24AA025E48 during
     *           boot(), or nullopt if never calibrated / the read failed.
     * @pubstate reads gFmAntCapCalibration; set once during boot().
     *
     * @author   Michele Bigi
     * @date     2026-08-19
     */
    [[nodiscard]] static std::optional<std::uint8_t>
    fmAntCapCalibration() noexcept;

    /**
     * @brief    saveFmAntCapCalibration — persist a new FM ANTCAP to EEPROM.
     *
     * @dname    saveFmAntCapCalibration
     * @param    antCap  Value found via a calibration sweep (0-128).
     * @return   true on success, false on an I2C failure.
     * @pubstate writes the 24AA025E48 user region and gFmAntCapCalibration.
     *           Does not itself change any live tuner state — callers must
     *           also call TunerService::setDefaultFmAntCap() to apply it.
     *
     * @author   Michele Bigi
     * @date     2026-08-19
     */
    [[nodiscard]] static bool saveFmAntCapCalibration(std::uint8_t antCap);

    /**
     * @brief    dabAntCapCalibration — saved DAB antenna calibration, if any.
     *
     * @dname    dabAntCapCalibration
     * @return   Calibrated ANTCAP (0-128) read from the 24AA025E48 during
     *           boot(), or nullopt if never calibrated / the read failed.
     * @pubstate reads gDabAntCapCalibration; set once during boot().
     *
     * @author   Michele Bigi
     * @date     2026-08-20
     */
    [[nodiscard]] static std::optional<std::uint8_t>
    dabAntCapCalibration() noexcept;

    /**
     * @brief    saveDabAntCapCalibration — persist a new DAB ANTCAP to EEPROM.
     *
     * @dname    saveDabAntCapCalibration
     * @param    antCap  Value found via a calibration sweep (0-128).
     * @return   true on success, false on an I2C failure.
     * @pubstate writes the 24AA025E48 user region and gDabAntCapCalibration.
     *           Does not itself change any live tuner state — callers must
     *           also call TunerService::setDefaultDabAntCap() to apply it.
     *
     * @author   Michele Bigi
     * @date     2026-08-20
     */
    [[nodiscard]] static bool saveDabAntCapCalibration(std::uint8_t antCap);

    /**
     * @brief    saveXtalCalibration — persist the Si4684 crystal trim.
     *
     * @dname    saveXtalCalibration
     * @param    ibias       Value found via POST /api/tuner/xtal-calibrate.
     * @param    ctun        Value found via POST /api/tuner/xtal-calibrate.
     * @param    xtalFreqHz  Value found via POST /api/tuner/xtal-calibrate.
     * @return   true on success, false on an I2C failure.
     * @pubstate writes the 24AA025E48 user region. Does not itself reboot
     *           the Si4684 — callers apply the values live via
     *           Si4684Tuner::recalibrateXtal() first; boot() reads this back
     *           on the next power-up so the trim survives a reboot.
     *
     * @author   Michele Bigi
     * @date     2026-08-24
     */
    [[nodiscard]] static bool saveXtalCalibration(std::uint8_t ibias,
                                                  std::uint8_t ctun,
                                                  std::uint32_t xtalFreqHz);

    /**
     * @brief    imageStoreState — Si4684 image store status for diagnostics.
     *
     * A build that embeds the Si4684 images fills the store in the
     * background after boot; a build without them refuses to start the
     * tuner (and rolls back an unconfirmed OTA image) while it is missing.
     *
     * @dname    imageStoreState
     * @return   "ready", "missing", "writing" or "unknown".
     * @pubstate reads the store state.
     *
     * @author   Michele Bigi
     * @date     2026-10-26
     */
    [[nodiscard]] static const char* imageStoreState() noexcept;
};

} // namespace hardware
