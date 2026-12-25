// uses-cert: stamp-file GOLD B6AF-EA4A-C67B-B041
/// @file
/// Values used by the tests of the sound stores.
#pragma once

#include <cstddef>
#include <cstdint>

namespace sound_store_test {

/// Scene slots the tests use, and the two that do not exist.
inline constexpr std::uint8_t kSceneSlot = 3;
inline constexpr std::uint8_t kOtherSceneSlot = 8;
inline constexpr std::uint8_t kSceneSlotBelow = 0;
inline constexpr std::uint8_t kSceneSlotAbove = 9;

/// Preset slots the tests use, and the one that does not exist.
inline constexpr std::uint8_t kPresetSlot = 0;
inline constexpr std::uint8_t kOtherPresetSlot = 9;
inline constexpr std::uint8_t kEmptyPresetSlot = 4;
inline constexpr std::uint8_t kPresetSlotAbove = 10;

/// Rounds of the test with two tasks.
inline constexpr std::size_t kRounds = 200;

}  // namespace sound_store_test
