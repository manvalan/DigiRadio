// uses-cert: stamp-file GOLD FA1E-505E-BE1D-5195
/// @file
/// Values of the tests of the wake sequence of the alarm.
#pragma once

#include <array>
#include <cstdint>

#include "core/point.hpp"
#include "core/unit_ranges.hpp"
#include "core/units.hpp"

namespace alarm_test {

/// The volume the listener chose, above the start of the alarm ramp.
inline constexpr core::VolumeLevel kChosenVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-200});

/// The instant the sequences of the tests begin.
inline constexpr core::Instant<core::ms> kWakeNow{core::Delay<core::ms>{0}};

/// The period of the services loop between two rounds.
inline constexpr core::Delay<core::ms> kRound{50};

/// Rounds that are more than the longest sequence without waits.
inline constexpr int kEnoughRounds = 20;

/// The minute the alarm of the tests fires for, and its identity.
inline constexpr std::int32_t kWakeMinute = 29984100;
inline constexpr std::uint32_t kWakeAlarmId = 3;

/// The station of the alarm of the tests, and one that is not stored.
inline constexpr core::Frequency<core::kHz> kWakeFmKhz{98200};
inline constexpr core::Frequency<core::kHz> kGoneFmKhz{101300};

/// A volume already below the start of the alarm ramp.
inline constexpr core::VolumeLevel kWhisperVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-600});

/// A saved volume above the start-up ceiling: the resume has a climb.
inline constexpr core::VolumeLevel kLoudVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{0});

/// The sources as the log names them, in the order of AudioSource.
inline constexpr std::array kSourceNames{"fm", "dab", "bt", "esp32",
                                         "beep"};

}  // namespace alarm_test
