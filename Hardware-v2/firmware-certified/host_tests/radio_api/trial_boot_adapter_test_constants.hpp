// uses-cert: stamp-file GOLD 04F5-9E8E-275D-B3E1
/// @file
/// Values of the tests of the port of POWER_UP of the trial. Data only.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace trial_boot_adapter_test {

/// IBIAS_RUN and CTUN of a trial, inside their ranges.
constexpr std::uint8_t kRunBias = 36;
constexpr std::uint8_t kTrim = 21;

/// IBIAS, TR_SIZE and ARG9 of a trial, inside their ranges and apart
/// from the factory values.
constexpr std::uint8_t kBias = 50;
constexpr std::uint8_t kTrSize = 9;
constexpr std::uint8_t kArg9 = 0x2A;

/// How many values a trial of POWER_UP sets.
constexpr std::size_t kValueCount = 5;

/// A TR_SIZE past its largest value, 15.
constexpr std::uint8_t kTrSizePastMax = 16;

/// The name of RadioError::Timeout.
constexpr std::string_view kTimeoutName = "timeout";

}  // namespace trial_boot_adapter_test
