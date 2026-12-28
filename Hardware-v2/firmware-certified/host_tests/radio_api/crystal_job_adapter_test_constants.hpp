// uses-cert: stamp-file GOLD 8F49-C117-0EC6-D398
/// @file
/// Values of the tests of the crystal job port.
#pragma once

#include <cstdint>

namespace radio_api_test {

/// The stations of a job, in kHz, and one outside the FM band.
constexpr std::int32_t kJobFirstKhz = 98100;
constexpr std::int32_t kJobSecondKhz = 105100;
constexpr std::int32_t kOutsideFmKhz = 50000;

/// Two capacitors tried and their offsets.
constexpr std::uint8_t kFirstTrial = 0;
constexpr std::int32_t kFirstTrialPpm = 9;
constexpr std::uint8_t kSecondTrial = 4;
constexpr std::int32_t kSecondTrialPpm = -3;

/// The values a job proposes and the error it measured.
constexpr std::uint8_t kProposedCtun = 4;
constexpr std::int32_t kProposedHz = 19199750;
constexpr std::int32_t kMeasuredPpm = -13;

/// Share of a job under way.
constexpr std::int32_t kHalfWay = 50;

}  // namespace radio_api_test
