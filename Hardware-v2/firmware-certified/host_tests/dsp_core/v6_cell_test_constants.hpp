// uses-cert: stamp-file GOLD 5654-9FB9-7590-C2A8
/// @file
/// Cells of program v6 written by the audio controls, repeated on purpose.
/// Values only: no function lives here.
#pragma once

#include <cstdint>

namespace dsp::test {

constexpr std::uint16_t kSourceMuteLeftCellV6 = 175;
constexpr std::uint16_t kSourceMuteRightCellV6 = 159;
constexpr std::uint16_t kMasterVolLeftCellV6 = 1466;
constexpr std::uint16_t kMasterVolRightCellV6 = 1460;
constexpr std::uint16_t kLoudnessCellV6 = 1517;

/// Cell that opens the beep; 1.0 sounds it.
constexpr std::uint16_t kBeepPressedCellV6 = 51;

/// The left volume cells of the radio and of the Bluetooth input.
constexpr std::uint16_t kInputRadioLeftCell = 139;
constexpr std::uint16_t kInputBluetoothLeftCell = 117;

/// A speaker volume, in tenths of a dB and in dB.
constexpr std::int32_t kSpeakerTenths = -125;
constexpr double kSpeakerDb = -12.5;

/// The master volume the v6 export ships, in dB.
constexpr double kShippedMasterDb = -30.0;

/// A level below 0 dB for the radio input.
constexpr double kRadioCutDb = 6.0;

/// The left volume cell of the ESP32 input.
constexpr std::uint16_t kInputEsp32LeftCell = 95;

/// An input half open and one closed, at -80 dB.
constexpr std::int32_t kHalfOpenWord = 0x00800000;
constexpr std::int32_t kClosedInputWord = 0x0000068E;

}  // namespace dsp::test
