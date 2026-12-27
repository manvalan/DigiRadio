// uses-cert: stamp-file GOLD 7891-8D28-86E1-831F
/// @file
/// Values of the tests of the port of POWER_UP of the trial. Data only.
#pragma once

#include <cstdint>
#include <string_view>

namespace trial_boot_adapter_test {

/// IBIAS_RUN and CTUN of a trial, inside their ranges.
constexpr std::uint8_t kRunBias = 36;
constexpr std::uint8_t kTrim = 21;

/// A TR_SIZE past its largest value, 15.
constexpr std::uint8_t kTrSizePastMax = 16;

/// The name of RadioError::Timeout.
constexpr std::string_view kTimeoutName = "timeout";

}  // namespace trial_boot_adapter_test
