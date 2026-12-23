// uses-cert: stamp-file GOLD 22E1-CE04-B207-471C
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
/// The chip is lent to another program on purpose.
inline constexpr char kDspMaintenanceDetail[] = "maintenance";

/// Reason of a failed DSP check, indexed by dsp::DspError.
inline constexpr std::array kDspErrorDetails{
    "spi",              "not_powered",       "unhealthy",
    "pll_no_lock",      "core_not_running",  "download",
    "bad_argument",     "timeout",           "bad_image",
    "option_mismatch",  "busy",              "outcome_unknown",
    "unstable",         "readback_mismatch", "foreign_program"};

static_assert(kDspErrorDetails.size()
                  == static_cast<std::size_t>(dsp::DspError::ForeignProgram)
                         + 1,
              "a DspError was added or removed: review the words");

}  // namespace dsp_ports
