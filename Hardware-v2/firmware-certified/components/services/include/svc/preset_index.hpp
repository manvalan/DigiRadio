// uses-cert: stamp-file GOLD B1C2-2A78-8AD2-ACB6
/// @file
/// Position of a station in the saved list.
#pragma once

#include <cstddef>

#include "core/bounded.hpp"
#include "svc/station_constants.hpp"

namespace svc {

/// Positions a list of kMaxStations can have.
// uses-cert: stamp GOLD 354F-AE2D-BAB8-A85A
struct PresetIndexRange {
    /// The first station.
    static constexpr std::size_t kMin = 0;
    /// The last station of a full list.
    static constexpr std::size_t kMax = kMaxStations - 1;
};

/// Position in the list, from 0. It is not the preset key of a station.
using PresetIndex = core::Bounded<std::size_t, PresetIndexRange>;

}  // namespace svc
