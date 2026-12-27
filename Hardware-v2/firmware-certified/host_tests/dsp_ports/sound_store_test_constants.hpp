// uses-cert: stamp-file GOLD 3EF5-5FE0-1379-5778
/// @file
/// Values used by the tests of the sound stores.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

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

/// A byte that is no record.
inline constexpr std::uint8_t kStrayByte = 90;

/// Rounds of the test with two tasks.
inline constexpr std::size_t kRounds = 200;

/// Rounds of a radio nobody touches, each a whole write delay long.
inline constexpr std::size_t kQuietRounds = 20;

/// Instants of the changes and of the ticks, from the boot.
inline constexpr core::Delay<core::ms> kStart{0};
inline constexpr core::Delay<core::ms> kSecondChange{4000};
inline constexpr core::Delay<core::ms> kJustBeforeWrite{13999};
inline constexpr core::Delay<core::ms> kWriteDue{14000};
inline constexpr core::Delay<core::ms> kJustBeforeRetry{23999};
inline constexpr core::Delay<core::ms> kRetryDue{24000};
inline constexpr core::Delay<core::ms> kLater{60000};
inline constexpr core::Delay<core::ms> kMuchLater{120000};

/// The first reload after a failed read, and one still too soon.
inline constexpr core::Delay<core::ms> kTooSoonToReload{999};
inline constexpr core::Delay<core::ms> kReloadDue{1000};

}  // namespace sound_store_test
