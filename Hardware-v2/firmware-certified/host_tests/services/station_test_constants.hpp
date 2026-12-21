// uses-cert: stamp-file GOLD B15E-2D28-A82C-BD8E
/// @file
/// Values used by the tests of the stations and of the station list.
#pragma once

#include <cstdint>

namespace station_test {

inline constexpr int kSlotBelowRange = 0;
inline constexpr int kLowestSlot = 1;
inline constexpr int kHighestSlot = 20;
inline constexpr int kSlotAboveRange = 21;

inline constexpr char kName[] = "Rai Radio 3";
inline constexpr char kLongestName[] = "abcdefghijklmnopqrstuvwxyz012345";
inline constexpr char kTooLongName[] = "abcdefghijklmnopqrstuvwxyz0123456";

inline constexpr std::uint32_t kLowestFmKhz = 87500;
inline constexpr std::uint32_t kHighestFmKhz = 108000;
inline constexpr std::uint32_t kFmBelowBandKhz = 87450;
inline constexpr std::uint32_t kFmAboveBandKhz = 108050;
inline constexpr std::uint32_t kFmOffRasterKhz = 87525;

}  // namespace station_test
