// uses-cert: stamp-file GOLD 2351-E2C0-8746-DDA9
/// @file
/// Values used only by the tests of the firmware version.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace core_test {

/// A well formed version.
constexpr std::string_view kVersionText = "1.2.3";

/// Its first number.
constexpr std::uint16_t kMajor = 1;

/// Its second number.
constexpr std::uint16_t kMinor = 2;

/// Its third number.
constexpr std::uint16_t kPatch = 3;

/// The largest number a part holds, in all three places.
constexpr std::string_view kLargestText = "65535.65535.65535";

/// The largest number a part holds.
constexpr std::uint16_t kLargestPart = 65535;

/// Texts that are not three numbers separated by dots.
constexpr std::array<std::string_view, 18> kMalformedTexts{
    "",       "1",      "1.2",    "1.2.3.4", "a.b.c",   "1..3",
    "+1.2.3", "-1.2.3", "1.-2.3", "1.2.+3",  "1.2.3a",  " 1.2.3",
    "1.2.3 ", ".2.3",   "1.2.",   "v1.2.3", "01.2.3", "1.2.00"};

/// Texts with a number one over the largest, in each place.
constexpr std::array<std::string_view, 3> kTooLargeTexts{
    "65536.0.0", "0.65536.0", "0.0.99999999999"};

/// Two releases in order: the patch counts as a number, not as a text.
constexpr std::string_view kOlderText = "1.2.9";

/// The release after it.
constexpr std::string_view kNewerText = "1.2.10";

/// A release with a higher minor.
constexpr std::string_view kNextMinorText = "1.3.0";

}  // namespace core_test
