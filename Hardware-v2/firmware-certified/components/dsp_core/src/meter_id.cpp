// uses-cert: stamp-file GOLD 10DC-DA58-2799-F0F1
/// @file
/// The level meters of DSP program v5 that the firmware reads.

#include "dsp/meter_id.hpp"

#include <array>
#include <cstddef>

#include "dsp/cell_map_meters_constants.hpp"

namespace dsp {

namespace {

/// The cell of every meter, in the order of MeterId.
constexpr std::array kMeterCells{kCellMeterRadioLeft, kCellMeterRadioRight,
    kCellMeterBluetoothLeft, kCellMeterBluetoothRight, kCellMeterEsp32Left,
    kCellMeterEsp32Right, kCellMeterOutBluetoothLeft,
    kCellMeterOutBluetoothRight, kCellMeterOutLineLeft,
    kCellMeterOutLineRight};

}  // namespace

// uses-cert: stamp GOLD 2065-5144-4EFA-9388
CellAddress meterCell(MeterId meter)
{
    return kMeterCells[static_cast<std::size_t>(meter)];
}

}  // namespace dsp
