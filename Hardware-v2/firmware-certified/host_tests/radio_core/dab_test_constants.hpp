// uses-cert: stamp-file GOLD 9334-5BB5-9E96-D963
/// @file
/// Values that the DAB host tests expect, written from the legacy driver
/// and the Band III plan, not from the code under test.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace radio_test {

/// First and last channel of the Band III plan.
constexpr std::size_t kFirstIndex = 0;
constexpr std::size_t kLastIndex = 37;
constexpr std::size_t kPastLastIndex = 38;
constexpr std::string_view kFirstName = "5A";
constexpr std::string_view kLastName = "13F";
constexpr std::uint32_t kFirstKhz = 174928;
constexpr std::uint32_t kLastKhz = 239200;

}  // namespace radio_test
