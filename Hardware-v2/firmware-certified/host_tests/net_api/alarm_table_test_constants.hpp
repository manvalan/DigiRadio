// uses-cert: stamp-file GOLD 1229-E316-4AC4-8268
/// @file
/// Values of the tests of /api/alarms.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace alarm_api_test {

/// Monday 2027-01-04 at 05:58 UTC: 06:58 in Rome, two minutes before the
/// alarm of the example of the contract.
constexpr std::int64_t kMondayMorningUtc = 1799042280;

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
