// uses-cert: stamp-file GOLD 3134-1F41-94D0-4C66
/// @file
/// The level meters of DSP program v5 that the firmware reads.
#pragma once

#include <cstdint>

#include "dsp/cell_address.hpp"

namespace dsp {

/// One channel of one meter: inputs first, then the outputs.
enum class MeterId : std::uint8_t {
    RadioLeft,
    RadioRight,
    BluetoothLeft,
    BluetoothRight,
    Esp32Left,
    Esp32Right,
    OutBluetoothLeft,
    OutBluetoothRight,
    OutLineLeft,
    OutLineRight,
};

/// The cell that holds the reading of the meter.
[[nodiscard]] CellAddress meterCell(MeterId meter);

}  // namespace dsp
