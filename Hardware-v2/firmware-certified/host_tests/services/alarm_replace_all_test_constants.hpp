// uses-cert: stamp-file GOLD DBF1-AA59-1CD3-80A8
/// @file
/// Values used by the tests of replacing the whole table.
#pragma once

#include <cstddef>
#include <cstdint>

namespace alarm_test {

inline constexpr std::uint32_t kComponentId = 7;

/// Rows with one value changed, and the places after the third one.
inline constexpr std::size_t kTimeChanges = 5;
inline constexpr std::size_t kMinuteRow = 3;
inline constexpr std::size_t kDaysRow = 4;
inline constexpr std::size_t kStationChanges = 4;
inline constexpr std::size_t kComponentRow = 3;
inline constexpr std::size_t kSoundChanges = 3;

}  // namespace alarm_test
