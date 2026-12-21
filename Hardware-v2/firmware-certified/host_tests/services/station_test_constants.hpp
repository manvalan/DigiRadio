// uses-cert: stamp-file GOLD 0E10-1E62-5910-9CD9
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

}  // namespace station_test
