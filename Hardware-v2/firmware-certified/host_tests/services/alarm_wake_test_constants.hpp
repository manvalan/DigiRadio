// uses-cert: stamp-file GOLD EBB5-8001-A7A0-B740
/// @file
/// Values of the tests of the wake sequence of the alarm.
#pragma once

#include <array>

#include "core/point.hpp"
#include "core/unit_ranges.hpp"
#include "core/units.hpp"

namespace alarm_test {

/// The volume the listener chose, above the start of the alarm ramp.
inline constexpr core::VolumeLevel kChosenVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-200});

/// The instant the sequences of the tests begin.
inline constexpr core::Instant<core::ms> kWakeNow{core::Delay<core::ms>{0}};

/// The sources as the log names them, in the order of AudioSource.
inline constexpr std::array kSourceNames{"fm", "dab", "bt", "esp32",
                                         "beep"};

}  // namespace alarm_test
