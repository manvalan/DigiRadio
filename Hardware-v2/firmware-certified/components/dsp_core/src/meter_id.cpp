// uses-cert: stamp-file GOLD EF42-9C4B-7B36-B520
/// @file
/// The level meters of DSP program v5 that the firmware reads.

#include "dsp/meter_id.hpp"

#include <array>
#include <cstddef>

#include "dsp/cell_map_v6_meters_constants.hpp"

namespace dsp {

namespace {

/// The cell of every meter, in the order of MeterId.
constexpr std::array kMeterCells{v6::kCellMeterRadioLeft,
    v6::kCellMeterRadioRight,
    v6::kCellMeterBluetoothLeft, v6::kCellMeterBluetoothRight,
    v6::kCellMeterEsp32Left,
    v6::kCellMeterEsp32Right, v6::kCellMeterOutBluetoothLeft,
    v6::kCellMeterOutBluetoothRight, v6::kCellMeterOutLineLeft,
    v6::kCellMeterOutLineRight};

}  // namespace

// uses-cert: stamp GOLD 2065-5144-4EFA-9388
CellAddress meterCell(MeterId meter)
{
    return kMeterCells[static_cast<std::size_t>(meter)];
}

}  // namespace dsp
