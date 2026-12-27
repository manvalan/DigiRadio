// uses-cert: stamp-file GOLD D308-B5C2-E950-00DC
/// @file
/// Values of the tests of /api/alarms.
#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace alarm_api_test {

/// Monday 2027-01-04 at 05:58 UTC: 06:58 in Rome, two minutes before the
/// alarm of the example of the contract.
constexpr std::int64_t kMondayMorningUtc = 1799042280;

/// How long a slow save holds the flash, long enough for a second PUT to
/// arrive while the first one saves.
constexpr std::chrono::milliseconds kSlowSave{50};

/// The FM stations of the list, in kHz; the example names the fourth.
constexpr auto kStationKhz =
    std::to_array<int>({88000, 92500, 95000, 101500});

/// The alarm of the example: 07:00, Monday to Friday, on preset 3.
constexpr int kExampleHour = 7;
constexpr int kExampleMinute = 0;
constexpr int kExampleDays = 31;
constexpr std::size_t kExamplePreset = 3;
constexpr core::Level<core::ddB> kExampleVolume{-200};
constexpr core::Delay<core::s> kExampleFadeIn{30};

}  // namespace alarm_api_test
