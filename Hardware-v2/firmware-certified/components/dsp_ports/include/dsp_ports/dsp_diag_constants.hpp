// uses-cert: stamp-file GOLD BCB2-42E2-3195-4028
/// @file
/// Words of the diag check of the DSP. This file holds values only.
#pragma once

#include <array>
#include <cstddef>

#include "dsp/dsp_error.hpp"

namespace dsp_ports {

/// The analog supply is off: there is no chip to judge.
inline constexpr char kDspAnalogOffDetail[] = "analog_off";
/// The supply is on and the start has not given its verdict yet.
inline constexpr char kDspStartingDetail[] = "starting";
/// The embedded program does not parse: the DSP stays off.
inline constexpr char kDspBadProgramDetail[] = "bad_program";
/// The chip is lent to another program on purpose.
inline constexpr char kDspMaintenanceDetail[] = "maintenance";

/// The detail of a pass: the word, the program the firmware holds and what
/// else is told.
inline constexpr char kDspProgramFormat[] = "%.*s prog=%.*s%s";
/// Added to a pass when the optical transmitter did not confirm.
inline constexpr char kDspOpticalInDoubt[] = " optical=unknown";
inline constexpr char kDspOpticalRefused[] = " optical=refused";
/// Digits of the program digest told.
inline constexpr int kDspProgramDigits = 8;

/// A detail that tells the words of the chip: the reason and each word.
inline constexpr char kDspWordsFormat[] = "%.*s status=%s pll=%s";
/// One word of the chip, as four hexadecimal digits.
inline constexpr char kDspWordFormat[] = "0x%04X";
/// Told in place of a word that was not read.
inline constexpr char kDspUnreadWord[] = "----";
/// Bytes of one word told, the terminating NUL included.
inline constexpr std::size_t kDspWordTextSize = sizeof("0x0000");

/// Reason of a failed DSP check, indexed by dsp::DspError.
inline constexpr std::array kDspErrorDetails{
    "spi",              "not_powered",       "unhealthy",
    "pll_no_lock",      "core_not_running",  "download",
    "bad_argument",     "timeout",           "bad_image",
    "option_mismatch",  "busy",              "outcome_unknown",
    "unstable",         "readback_mismatch", "foreign_program",
    "held_stopping",    "held_sleep_fade",   "held_dsp_download",
    "held_ota",         "held_restart",      "held_standby"};

static_assert(kDspErrorDetails.size()
                  == static_cast<std::size_t>(dsp::DspError::HeldStandby) + 1,
              "a DspError was added or removed: review the words");

}  // namespace dsp_ports
