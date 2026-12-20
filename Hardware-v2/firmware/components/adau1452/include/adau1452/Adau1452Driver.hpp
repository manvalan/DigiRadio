/**
 * @file    Adau1452Driver.hpp
 * @brief   ADAU1452 over the SPI slave port: boot, safeload, cell access.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * Register addresses and sequences: ADAU1452 data sheet Rev. D, sections
 * System Initialization Sequence (Table 27), SPI Slave Port, Self Boot and
 * Software Safeload (Table 62).
 *
 * @author  Michele Bigi
 * @date    2026-10-31
 */
#pragma once

#include "core/ActiveSource.hpp"
#include "core/AudioLevels.hpp"
#include "core/AudioProfile.hpp"
#include "core/EqBandIndex.hpp"
#include "core/EqProfile.hpp"
#include "core/FrequencyHz.hpp"
#include "core/GainDb.hpp"
#include "core/IDspProgramSource.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

namespace adau1452 {

/**
 * @brief    Adau1452Error — failure causes of the driver.
 *
 * @dname    Adau1452Error
 * @return   n/a (type)
 * @pubstate n/a
 *
 * @author   Michele Bigi
 * @date     2026-10-31
 */
enum class Adau1452Error {
    NotBooted,
    SpiFailed,
    ProgramMissing,
    DownloadFailed,
    CellsMissing,
    InvalidParameter,
    ForeignProgram, ///< SigmaStudio+ loaded another program: cells unknown.
};

/**
 * @brief    Biquad — one stage in the program's convention.
 *
 * @dname    Biquad
 * @return   n/a (type)
 * @pubstate y = b0*x + b1*x1 + b2*x2 + a1*y1 + a2*y2, as the v1 presets and
 *           the v5 README: the feedback terms carry the opposite sign of
 *           the RBJ cookbook.
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
struct Biquad {
    float b0;
    float b1;
    float b2;
    float a1;
    float a2;
};

/** Identity stage: passes the signal unchanged. */
inline constexpr Biquad kFlatBiquad = {1.0F, 0.0F, 0.0F, 0.0F, 0.0F};

/**
 * @brief    TestSignal — what TEST_SELECT sends to the outputs.
 *
 * @dname    TestSignal
 * @return   n/a (type)
 * @pubstate Off is the programme; the others replace it.
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
enum class TestSignal : std::uint8_t { Off = 0, Tone = 1, PinkNoise = 2 };

/**
 * @brief    TrimInput — the three inputs with a level trim.
 *
 * @dname    TrimInput
 * @return   n/a (type)
 * @pubstate order of cells::kTrim, two cells each.
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
enum class TrimInput : std::uint8_t { Radio = 0, Bluetooth = 1, Esp32 = 2 };

/** Every meter in dB, order of cells::kVu: radio, BT1058, ESP32, output to
 *  the BT1058, line output (TOSLINK and ESP32), each L then R. */
using VuLevels = std::array<float, 10>;
/** Analyser bands in dB: 60, 200, 800, 3000 and 10000 Hz. */
using BandLevels = std::array<float, 5>;

/**
 * @brief    Adau1452Pins — board wiring of the slave port.
 *
 * @dname    Adau1452Pins
 * @return   n/a (type)
 * @pubstate Immutable wiring snapshot from board_pins.hpp.
 *
 * @author   Michele Bigi
 * @date     2026-10-31
 */
struct Adau1452Pins {
    int spiHost;   ///< Bus initialised elsewhere, shared with the Si4684.
    int csGpio;    ///< SS/ADDR0.
    int resetGpio; ///< RESET#, active low.
    int selfBootGpio; ///< SELFBOOT, high impedance leaves it to its pull-up.
};

/**
 * @brief    Adau1452Driver — owns reset, the SPI device and parameter writes.
 *
 * @dname    Adau1452Driver
 * @param    pins           Board wiring.
 * @param    programSource  RAM download, used when self boot fails.
 * @return   n/a (type)
 * @pubstate booted_ after a self boot or a RAM download.
 *
 * @author   Michele Bigi
 * @date     2026-10-31
 */
class Adau1452Driver {
public:
    Adau1452Driver(Adau1452Pins pins, core::IDspProgramSource& programSource);
    Adau1452Driver(const Adau1452Driver&) = delete;
    Adau1452Driver& operator=(const Adau1452Driver&) = delete;

    /**
     * @brief    boot — reset, wait for self boot, fall back to a RAM download.
     *
     * @dname    boot
     * @param    skipSelfBoot  Go straight to the RAM download.
     * @return   Ok when a program runs, or Adau1452Error.
     * @pubstate leaves the slave port in SPI mode even on failure, so the
     *           Si4684 can use the bus: until then the ADAU1452 would read
     *           its traffic as I2C.
     *
     * @author   Michele Bigi
     * @date     2026-10-31
     */
    [[nodiscard]] std::expected<void, Adau1452Error> boot(
        bool skipSelfBoot = false);

    /**
     * @brief    resetIntoSpiMode — pulse RESET# and enter SPI slave mode.
     *
     * @dname    resetIntoSpiMode
     * @param    selfBoot  false holds SELFBOOT low across the reset edge, the
     *                     only moment it is read, so nothing touches the
     *                     EEPROM and no panic follows a blank one.
     * @return   Ok, or Adau1452Error.
     * @pubstate clears booted_; leaves SELFBOOT released afterwards.
     *
     * @author   Michele Bigi
     * @date     2026-11-01
     */
    [[nodiscard]] std::expected<void, Adau1452Error> resetIntoSpiMode(
        bool selfBoot);

    /**
     * @brief    download — replay a program over the slave port.
     *
     * @dname    download
     * @param    program  Export of SigmaStudio+, starting at SOFT_RESET.
     * @return   Ok, or Adau1452Error.
     * @pubstate sets booted_ on success.
     *
     * @author   Michele Bigi
     * @date     2026-10-31
     */
    [[nodiscard]] std::expected<void, Adau1452Error> download(
        const core::DspProgram& program);

    /**
     * @brief    setRegisterOverride — replace one 16-bit control register
     *           write of every program this driver downloads, and write the
     *           value right after a self boot too. Board workarounds use it,
     *           such as SERIAL_BYTE_5_0 (0xF214) = slave on boards whose
     *           BCLK_OUT1/LRCLK_OUT1 pins are shorted. address 0 clears it.
     *
     * @author   Michele Bigi
     * @date     2026-12-20
     */
    void setRegisterOverride(std::uint16_t address, std::uint16_t value) noexcept
    {
        overrideAddress_ = address;
        overrideValue_ = value;
    }

    [[nodiscard]] bool isBooted() const noexcept { return booted_; }
    [[nodiscard]] bool selfBooted() const noexcept { return selfBooted_; }

    [[nodiscard]] std::expected<void, Adau1452Error> applyProfile(
        const core::AudioProfile& profile);
    [[nodiscard]] std::expected<void, Adau1452Error> selectSource(
        core::ActiveSource source);
    [[nodiscard]] std::expected<void, Adau1452Error> applyEq(
        const core::EqProfile& eq);
    [[nodiscard]] std::expected<void, Adau1452Error> setMasterVolume(
        core::GainDb left, core::GainDb right);
    [[nodiscard]] std::expected<void, Adau1452Error> setEqBand(
        core::EqBandIndex band, core::GainDb gain, core::FrequencyHz center,
        float q);
    [[nodiscard]] std::expected<void, Adau1452Error> setBeepEnabled(
        bool enabled);
    [[nodiscard]] std::expected<void, Adau1452Error> setBassBoostLevel(
        core::EnhanceLevel level);
    [[nodiscard]] std::expected<void, Adau1452Error> setStereoSpreadLevel(
        core::EnhanceLevel level);
    [[nodiscard]] std::expected<void, Adau1452Error> writeRawParam(
        unsigned address, float value);
    [[nodiscard]] std::expected<core::AudioLevels, Adau1452Error> readLevels();

    /**
     * @brief    writeRaw — write bytes straight to the DSP's memory map.
     *
     * @dname    writeRaw
     * @param    address  First address.
     * @param    data     Whole words for that memory.
     * @return   Ok, or Adau1452Error.
     * @pubstate none. For the SigmaStudio+ bridge.
     *
     * @author   Michele Bigi
     * @date     2026-11-01
     */
    [[nodiscard]] std::expected<void, Adau1452Error> writeRaw(
        std::uint16_t address, std::span<const std::uint8_t> data);

    /**
     * @brief    safeloadRaw — safeload 4-byte words, five at a time.
     *
     * @dname    safeloadRaw
     * @param    address  First target address.
     * @param    data     Big-endian words.
     * @return   Ok, or Adau1452Error.
     * @pubstate none. For the SigmaStudio+ bridge.
     *
     * @author   Michele Bigi
     * @date     2026-11-01
     */
    [[nodiscard]] std::expected<void, Adau1452Error> safeloadRaw(
        std::uint16_t address, std::span<const std::uint8_t> data);

    /**
     * @brief    readRaw — read bytes straight from the DSP's memory map.
     *
     * @dname    readRaw
     * @param    address  First address.
     * @param    data     Receives whole words for that memory.
     * @return   Ok, or Adau1452Error.
     * @pubstate none. For the SigmaStudio+ bridge.
     *
     * @author   Michele Bigi
     * @date     2026-11-01
     */
    [[nodiscard]] std::expected<void, Adau1452Error> readRaw(
        std::uint16_t address, std::span<std::uint8_t> data);

    /**
     * @brief    writeRegister — write one 16-bit control register.
     *
     * @dname    writeRegister
     * @param    address  Register address.
     * @param    value    Register value.
     * @return   Ok, or Adau1452Error.
     * @pubstate none
     *
     * @author   Michele Bigi
     * @date     2026-10-31
     */
    [[nodiscard]] std::expected<void, Adau1452Error> writeRegister(
        std::uint16_t address, std::uint16_t value);

    /**
     * @brief    readRegister — read one 16-bit control register.
     *
     * @dname    readRegister
     * @param    address  Register address.
     * @return   Value, or Adau1452Error.
     * @pubstate none
     *
     * @author   Michele Bigi
     * @date     2026-10-31
     */
    [[nodiscard]] std::expected<std::uint16_t, Adau1452Error> readRegister(
        std::uint16_t address);

    /**
     * @brief    writeCell — direct 32-bit write to data memory.
     *
     * @dname    writeCell
     * @param    address  Data memory address.
     * @param    value    Raw word.
     * @return   Ok, or Adau1452Error.
     * @pubstate none: applies at once, unlike a safeload.
     *
     * @author   Michele Bigi
     * @date     2026-10-31
     */
    [[nodiscard]] std::expected<void, Adau1452Error> writeCell(
        std::uint16_t address, std::int32_t value);

    /**
     * @brief    readCell — direct 32-bit read from data memory.
     *
     * @dname    readCell
     * @param    address  Data memory address.
     * @return   Raw word, or Adau1452Error.
     * @pubstate none
     *
     * @author   Michele Bigi
     * @date     2026-10-31
     */
    [[nodiscard]] std::expected<std::int32_t, Adau1452Error> readCell(
        std::uint16_t address);

    /**
     * @brief    setMuted — output mute with the program's hardware slew.
     *
     * @dname    setMuted
     * @param    muted  true silences the BT1058 output.
     * @return   Ok, or Adau1452Error.
     * @pubstate none
     *
     * @author   Michele Bigi
     * @date     2026-12-10
     */
    [[nodiscard]] std::expected<void, Adau1452Error> setMuted(bool muted);

    /** Linear volume the loudness block follows; 1.0 means no boost. */
    [[nodiscard]] std::expected<void, Adau1452Error> setLoudnessLevel(
        float linear);
    /** Level trim of one input, both channels. */
    [[nodiscard]] std::expected<void, Adau1452Error> setSourceTrim(
        TrimInput input, core::GainDb gain);
    /** Raw coefficients of one of the ten EQ stages, 0 included. */
    [[nodiscard]] std::expected<void, Adau1452Error> setEqStage(
        std::size_t stage, const Biquad& biquad);
    /** Peaking filter on stages 6-9, which core::EqProfile does not reach. */
    [[nodiscard]] std::expected<void, Adau1452Error> setExtraEqBand(
        std::size_t stage, core::GainDb gain, core::FrequencyHz center,
        float q);
    /** One of the four adaptive EQ stages. */
    [[nodiscard]] std::expected<void, Adau1452Error> setAdaptiveStage(
        std::size_t stage, const Biquad& biquad);
    /** Super Bass on or off; intensity scales the compiled 1.3, 0 to 2. */
    [[nodiscard]] std::expected<void, Adau1452Error> setBassEnhancer(
        bool on, float intensityScale);
    /** Most the auto volume may add, in dB (compiled 12). */
    [[nodiscard]] std::expected<void, Adau1452Error> setAutoLevelMaxGain(
        float db);
    /** 2x2 matrix after the bass boost: out L = ll*L + lr*R, out R = rl*L
     *  + rr*R. Balance, mono and width are all written through it. */
    [[nodiscard]] std::expected<void, Adau1452Error> setStereoMatrix(
        float ll, float lr, float rl, float rr);
    /** Programme gain under the beep, linear, with hardware slew. */
    [[nodiscard]] std::expected<void, Adau1452Error> setDucking(float linear);
    /** Level of the beep added on top of the programme, linear. */
    [[nodiscard]] std::expected<void, Adau1452Error> setBeepMixLevel(
        float linear);
    [[nodiscard]] std::expected<void, Adau1452Error> setTestSignal(
        TestSignal signal);
    /** TOSLINK delay, 0 to 150 ms in whole samples at 48 kHz. */
    [[nodiscard]] std::expected<void, Adau1452Error> setToslinkDelayMs(
        unsigned milliseconds);
    [[nodiscard]] std::expected<VuLevels, Adau1452Error> readVu();
    [[nodiscard]] std::expected<BandLevels, Adau1452Error> readBands();

    /**
     * @brief    foreignProgram — whether SigmaStudio+ replaced the program.
     *
     * @dname    foreignProgram
     * @return   true after the bridge wrote program memory or SOFT_RESET.
     * @pubstate cleared by the next boot(). Until then every cell write
     *           fails with ForeignProgram: the addresses may point anywhere.
     *
     * @author   Michele Bigi
     * @date     2026-12-10
     */
    [[nodiscard]] bool foreignProgram() const noexcept { return foreign_; }

private:
    [[nodiscard]] std::expected<void, Adau1452Error> ensureDevice();
    [[nodiscard]] std::expected<void, Adau1452Error> ensureReady() const;
    [[nodiscard]] std::expected<bool, Adau1452Error> waitForSelfBoot();
    [[nodiscard]] std::expected<void, Adau1452Error> transfer(
        std::uint8_t rw, std::uint16_t address, std::span<const std::uint8_t> tx,
        std::span<std::uint8_t> rx);
    [[nodiscard]] std::expected<void, Adau1452Error> writeBlock(
        std::uint16_t address, std::span<const std::uint8_t> data);
    [[nodiscard]] std::expected<void, Adau1452Error> safeload(
        std::uint16_t target, std::span<const std::int32_t> words);

    [[nodiscard]] std::expected<void, Adau1452Error> writeBassBlock(
        std::size_t block, float t);
    [[nodiscard]] std::expected<void, Adau1452Error> writeStereo(
        const std::array<std::uint16_t, 2>& cells, std::int32_t value);
    [[nodiscard]] std::expected<void, Adau1452Error> readDb(
        std::span<const std::uint16_t> cells, std::span<float> db);

    Adau1452Pins pins_;
    core::IDspProgramSource& programSource_;
    void* device_;
    SemaphoreHandle_t lock_;
    bool booted_;
    bool selfBooted_;
    bool foreign_;
    std::uint16_t overrideAddress_ = 0U;
    std::uint16_t overrideValue_ = 0U;
};

} // namespace adau1452
