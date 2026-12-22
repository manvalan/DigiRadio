/**
 * @file    board_v2.hpp
 * @brief   v2 board power domain and the control buses that span it.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * @author  Michele Bigi
 * @date    2026-10-31
 */
#pragma once

#include <string>

#include "adau1452/Adau1452Driver.hpp"
#include "adau1452/Adau1452Dsp.hpp"
#include "si4684/Si4684Driver.hpp"

#include "driver/i2c_master.h"

namespace board_v2 {

/**
 * @brief    enableAnalog — switch 3V3_AUDIO on with every audio pin floating.
 *
 * @dname    enableAnalog
 * @return   true when the rail was commanded on.
 * @pubstate drives ENABLE_ANALOG; holds SMODE low for the Si4684.
 *
 * @author   Michele Bigi
 * @date     2026-10-31
 */
[[nodiscard]] bool enableAnalog();

/**
 * @brief    disableAnalog — release every audio pin, then drop 3V3_AUDIO.
 *
 * @dname    disableAnalog
 * @pubstate leaves the audio pins high impedance. A driven pin would feed
 *           the unpowered chips through their protection diodes.
 *
 * @author   Michele Bigi
 * @date     2026-10-31
 */
void disableAnalog();

/**
 * @brief    initBuses — create the control SPI bus and the I2C bus.
 *
 * @dname    initBuses
 * @return   true when both exist; repeat calls do nothing.
 * @pubstate owns SPI2_HOST and the I2C master bus for the process lifetime.
 *
 * @author   Michele Bigi
 * @date     2026-10-31
 */
[[nodiscard]] bool initBuses();

/**
 * @brief    i2cBus — borrow the I2C master bus.
 *
 * @dname    i2cBus
 * @return   Bus handle, or nullptr before initBuses().
 * @pubstate reads the handle.
 *
 * @author   Michele Bigi
 * @date     2026-10-31
 */
[[nodiscard]] i2c_master_bus_handle_t i2cBus() noexcept;

/**
 * @brief    initControlI2c — bring up only the 3V3_DIGITAL I2C bus.
 *
 * @dname    initControlI2c
 * @pubstate creates the I2C master bus; leaves SPI and the audio pins alone.
 */
[[nodiscard]] bool initControlI2c();

/**
 * @brief    dsp — borrow the DSP driver, defined by the bootstrap.
 *
 * @dname    dsp
 * @return   Driver with static lifetime.
 * @pubstate none
 *
 * @author   Michele Bigi
 * @date     2026-11-01
 */
[[nodiscard]] adau1452::Adau1452Driver& dsp() noexcept;

/**
 * @brief    audioDsp — borrow the IDsp with the v5 features.
 *
 * @dname    audioDsp
 * @return   Adau1452Dsp with static lifetime.
 * @pubstate none
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
[[nodiscard]] adau1452::Adau1452Dsp& audioDsp() noexcept;

/** The Si4684 driver, for the line-test image. */
[[nodiscard]] si4684::Si4684Driver& si4684() noexcept;

/**
 * @brief    si4684SelfTest — safe-mode bring-up of the Si4684 alone.
 *
 * Needs the analog side on and the ADAU1452 left in reset. Boots the DAB
 * image over HOST_LOAD, reads part info and system state, checks the INTB
 * line (GPIO16) with CTSIEN, and with syncFlash also checks U7 (CRC32),
 * writes the images there when they differ and boots once more from U7.
 * Run once per restart: switching the analog side off releases the SPI pins.
 *
 * @return   a plain-text transcript.
 */
[[nodiscard]] std::string si4684SelfTest(bool syncFlash, std::uint8_t ctun = 0);

/**
 * @brief    prepareStorage — bring up U3 (GPIO52-55, SPI3) as a LittleFS
 *           volume at /storage and copy the Si4684 and ADAU1452 images in.
 *
 * Formats the whole chip only when the volume does not mount. Writes
 * /storage/si4684/{patch,dab,fm}.bin and /storage/adau1452/{program,
 * selfboot}.bin, reads each one back and compares it with the app copy.
 * Touches neither the analog side nor the ADAU1452 EEPROM.
 *
 * @return   a plain-text transcript.
 */
[[nodiscard]] std::string prepareStorage();

/**
 * @brief    dspSelfTest — ADAU1452 program download over SPI (self boot
 *           skipped, EEPROM untouched), outputs muted, test tone on, meters.
 */
[[nodiscard]] std::string dspSelfTest();

/**
 * @brief    espI2sDisabled — this board has the ADAU1452 <-> ESP32 I2S link
 *           switched off (NVS "board"/"esp_i2s_off"), e.g. because
 *           BCLK_OUT1 and LRCLK_OUT1 are shorted. The ADAU1452 then runs
 *           SDATA_OUT1 as a slave (0xF214 = 0x2400) so the two pins are
 *           inputs, and the firmware does not open the ESP32 I2S sink.
 * @date     2026-12-20
 */
[[nodiscard]] bool espI2sDisabled();

/** @brief setEspI2sDisabled — store the flag above; takes effect at the next ADAU boot. */
[[nodiscard]] bool setEspI2sDisabled(bool off);

/** @brief applyBoardQuirks — hand the per-board ADAU1452 overrides to the driver. */
void applyBoardQuirks();

/** Line-test image: for this boot, run the ESP32 I2S link (OUT1 master)
 *  even when the "I2S ESP32 spento" option is stored. */
void ignoreEspI2sOption(bool ignore);

/** The option is stored and not ignored for this boot. */
[[nodiscard]] bool espI2sLinkOff();

/** Save a boot milestone in NVS "diag"/"bootstep" (read after a rollback). */
void bootStep(const char* what);

/** @brief si4684FmTest — HOST_LOAD boot of the FM image, part info, back in reset. */
[[nodiscard]] std::string si4684FmTest();

/** @brief eepromWrite — write and verify the v5 self boot image in U14. */
[[nodiscard]] std::string eepromWrite();

/**
 * @brief u7Probe — read-only check of U7 through the Si4684 (analog on):
 *        patch, flash properties, FLASH_CHECK_CRC32 with RESP4. nvClockKHz 0
 *        keeps the chip's default NVSPI clock. Never erases or writes.
 */
[[nodiscard]] std::string u7Probe(std::uint16_t nvClockKHz);

/** @brief u7Hold — Si4684 patched and out of reset for holdMs (U7 meter check). */
[[nodiscard]] std::string u7Hold(std::uint32_t holdMs);

/** @brief eepromProbe — read-only check of U14 through the writer program. */
[[nodiscard]] std::string eepromProbe();

} // namespace board_v2
