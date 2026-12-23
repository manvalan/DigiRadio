// uses-cert: stamp-file GOLD 764A-3247-8B07-29ED
/// @file
/// The levels of all meters and bands at one moment.
#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <utility>

#include "core/quantity.hpp"
#include "dsp/boot_instant.hpp"
#include "dsp/meter_constants.hpp"
#include "dsp/meter_id.hpp"
#include "dsp/meter_sweep_constants.hpp"

namespace dsp {

/// Levels at the floor, one for each index: a level has no value of its own.
template <std::size_t... Index>
constexpr std::array<core::Level<core::ddBFS>, sizeof...(Index)>
// uses-cert: stamp GOLD FBF1-D994-DD05-E09E
floorLevels(std::index_sequence<Index...> /*indices*/)
{
    return {(static_cast<void>(Index), kMeterFloor)...};
}

/// The levels of the meters before they are read.
constexpr auto kSilentMeters =
    floorLevels(std::make_index_sequence<kMeterCount>{});

/// The levels of the bands before they are read.
constexpr auto kSilentBands =
    floorLevels(std::make_index_sequence<kBandCells.size()>{});

/// One sweep of the meters.
// uses-cert: stamp GOLD D86D-33B9-2DE5-77C9
struct MeterSweep {
    /// The meters, in the order of MeterId.
    std::array<core::Level<core::ddBFS>, kMeterCount> meters = kSilentMeters;
    /// The analyser bands, from the lowest.
    std::array<core::Level<core::ddBFS>, kBandCells.size()> bands =
        kSilentBands;
    /// When the sweep began.
    BootInstant at{};
    /// How long it held the DSP task.
    std::chrono::milliseconds took{};

    /// The level of one meter.
    // uses-cert: stamp GOLD 17E2-D337-F549-B6D3
    [[nodiscard]] core::Level<core::ddBFS> level(MeterId meter) const
    {
        return meters[static_cast<std::size_t>(meter)];
    }
};

}  // namespace dsp
