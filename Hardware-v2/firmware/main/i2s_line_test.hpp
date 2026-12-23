/**
 * @file    i2s_line_test.hpp
 * @brief   Line-test image only: every digital audio line of the v2 board
 *          checked without a meter (DSP OUT1, ESP32 -> IN2, Si4684 -> IN0,
 *          BT1058 OUT0/IN1, S/PDIF).
 *
 * Each line is proved by a contrast the test controls: a known signal on,
 * then off. A line stuck at 0 or 1 reads silent both times, a floating one
 * reads loud both times, so neither passes.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include <string>
#include <vector>

namespace i2s_line_test {

/** Outcome of one line. */
/** Info: measured and reported, never a pass or a fail (temperatures). */
enum class LineResult { Pass, Fail, Skip, NotTestable, Info };

/** What a run does besides the six lines. */
/** parte= of /api/i2s/run. */
enum class RunPart : int { All = 0, Lines13 = 1, Bt = 2 };

struct RunOptions {
    /** Lines 1 and 2 even with the board's "I2S ESP32 spento" option stored
     *  (only where the OUT1 bridge is known to be fixed). */
    bool forceEspI2s = false;
    /** Sweeps (4-scansione-frequenze.md), each on its own; the base run
     *  does none. Si4684 wake tone amplitude and frequency: */
    bool sweepRadio = false;
    /** ESP32 sine 100 Hz-20 kHz on IN2: */
    bool sweepEsp = false;
    /** DSP test tone at each frequency, captured from OUT1: */
    bool sweepDsp = false;
    /** Above 0: phone test only (line 5 with a real phone) for this many
     *  seconds, in place of the six lines. */
    int phoneSeconds = 0;
    /** Above 0: AT+PROFILE value tried first for the BT1058 source role. */
    int sourceProfile = 0;
    /** All lines, only lines 1-3, or only the BT1058 lines (with line 1). */
    RunPart part = RunPart::All;
    /** Not empty: only line 4, to this Bluetooth speaker (12 hex digits). */
    std::string speakerMac;
};

/** One line of the report: name, outcome and the numbers measured. */
struct LineVerdict {
    std::string line;
    LineResult result;
    std::string detail;
};

/**
 * Runs the whole sequence in one analog cycle: 3V3_AUDIO on, ADAU1452 v5
 * over SPI, every line, then the Si4684 back in reset, the DSP muted and
 * 3V3_AUDIO off, also when a step fails. Writes nothing to U3, U7, U14,
 * NVS or the flash. Call once per boot, with the analog side off and never
 * switched on since boot (the audio SPI pins are not reattached after an
 * analog off).
 *
 * @param   options  see RunOptions.
 * @return  The verdicts, in line order.
 */
[[nodiscard]] std::vector<LineVerdict> run(const RunOptions& options);

/** Text report: one block per line and a last line "RISULTATO ...". */
[[nodiscard]] std::string report(const std::vector<LineVerdict>& verdicts);

} // namespace i2s_line_test
