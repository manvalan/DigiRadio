// uses-cert: stamp-file GOLD EFB2-07ED-7601-96A0
/// @file
/// What one sweep of the meters reads and when. Values only: no function
/// lives here.
#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "dsp/cell_map_v6_meters_constants.hpp"
#include "dsp/meter_types.hpp"

namespace dsp {

/// Meters of MeterId.
constexpr std::size_t kMeterCount =
    static_cast<std::size_t>(MeterId::OutLineRight) + 1;

/// Cells of the analyser bands, from the lowest.
constexpr std::array kBandCells{v6::kCellMeterBand60, v6::kCellMeterBand200,
    v6::kCellMeterBand800, v6::kCellMeterBand3000, v6::kCellMeterBand10000};

/// Reads of one cell in a sweep; odd, so that one read is the middle one.
constexpr std::uint8_t kSweepReads = 5;

/// Time between two reads of one cell.
constexpr core::Delay<core::us> kSweepStep{200};

/// The reads of one cell.
constexpr PhaseSpread kSweepSpread{kSweepStep,
    MeterReads::fixed(kSweepReads)};

/// Time between two sweeps.
constexpr std::chrono::milliseconds kMeterSweepPeriod{1000};

/// The meters are swept only while someone asked for them this recently.
constexpr std::chrono::milliseconds kMeterDemandWindow{10000};

/// No sweep this long after a command: a change of source or a ramp of the
/// services is a run of commands with gaps between them.
constexpr std::chrono::milliseconds kMeterQuietAfterCommand{2000};

}  // namespace dsp
