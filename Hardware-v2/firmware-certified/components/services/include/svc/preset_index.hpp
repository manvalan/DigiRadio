// uses-cert: stamp-file GOLD 5EC9-3AFD-A849-558A
/// @file
/// Position of a station in the saved list.
#pragma once

#include <cstddef>

#include "core/bounded.hpp"
#include "svc/station_constants.hpp"

namespace svc {

/// Positions a list of kMaxStations can have.
// uses-cert: stamp GOLD 79F1-B764-9AB1-589A
struct PresetIndexRange {
    /// The first station.
    static constexpr std::size_t kMin = 0;
    /// The last station of a full list.
    static constexpr std::size_t kMax = kMaxStations - 1;
};

/// Position in the list, from 0. It is not the preset key of a station.
using PresetIndex = core::Bounded<std::size_t, PresetIndexRange>;

}  // namespace svc
