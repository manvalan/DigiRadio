// uses-cert: stamp-file GOLD 65EF-C944-1A12-54B7
/// @file
/// Cells, words and levels of the tests of the beep and of the listening
/// desk. Values only: no function lives here.
#pragma once

#include <cstddef>
#include <cstdint>

namespace dsp::test {

/// The left volume cells of the radio and of the Bluetooth input.
constexpr std::uint16_t kDeskRadioCell = 139;
constexpr std::uint16_t kDeskBluetoothCell = 117;

/// The duck word at -40 dB and at 0 dB.
constexpr std::int32_t kWordDucked = 0x00028F5C;
constexpr std::int32_t kWordNotDucked = 0x01000000;

/// The level a test gives an input, in dB, and its 8.24 word.
constexpr double kDeskTrimDb = -6;
constexpr std::int32_t kWordDeskTrim = 0x00804DCE;

/// A level the range of a trim holds and a test never writes.
constexpr double kDeskOtherTrimDb = 3;

/// A transfer inside the cross of a change of source, counted from the start
/// of the command, after the gate of the beep is closed.
constexpr std::size_t kTransferInDeskCross = 100;

/// A transfer inside the repair of that cross.
constexpr std::size_t kTransferInDeskRepair = 110;

}  // namespace dsp::test
