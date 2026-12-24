// uses-cert: stamp-file GOLD 4CEE-3195-B807-E005
/// @file
/// Values used by the tests of the composition of the services.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"
#include "core/units.hpp"

namespace compose_test {

/// The instant of the boot.
inline constexpr core::Delay<core::ms> kAtBoot{0};

/// The instant of the first choice of the listener.
inline constexpr core::Delay<core::ms> kChoiceAt{1000};

/// The last instant at which that choice is still too young to be written.
inline constexpr core::Delay<core::ms> kTooEarlyToWrite{10999};

/// The instant at which it is written.
inline constexpr core::Delay<core::ms> kWriteDue{11000};

/// A chosen volume below the start-up ceiling: -42 dB.
inline constexpr auto kChosenVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-420});

/// The FM frequency of the last station, in kHz.
inline constexpr std::uint32_t kStationKhz = 101500;

/// Bytes each part may take in the "services" health section, name, quotes
/// and colon included.
inline constexpr std::size_t kStationsQuotaBytes = 70;
inline constexpr std::size_t kPlaybackQuotaBytes = 80;
inline constexpr std::size_t kSourceQuotaBytes = 70;

/// Bytes around a name in the member: two quotes and the colon.
inline constexpr std::size_t kMemberMarkBytes = 2 + 1;

/// Skipped legacy stations at their longest.
inline constexpr std::uint8_t kMostSkipped = 255;

/// Stations added by the test of the count.
inline constexpr std::size_t kSavedStations = 2;

/// Stations in a full list.
inline constexpr std::size_t kFullList = 20;

/// The second FM frequency, in kHz.
inline constexpr std::uint32_t kOtherStationKhz = 90000;

/// FM raster step, in kHz.
inline constexpr std::uint32_t kRasterKhz = 50;

}  // namespace compose_test
