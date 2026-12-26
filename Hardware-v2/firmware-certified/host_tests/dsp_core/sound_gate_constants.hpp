// uses-cert: stamp-file GOLD CD1E-0C25-6BD5-96C2
/// @file
/// Volumes of the tests of the gate of the sound, in dB.
#pragma once

namespace dsp::test {

/// The volume of the chip in the tests of the rule, and around it.
inline constexpr double kGateNow = -20.0;
inline constexpr double kGateLower = -21.0;
inline constexpr double kGateHigher = -19.0;
/// Below and above the start volume of the bench.
inline constexpr double kBelowStart = -12.0;
inline constexpr double kAboveStart = -3.0;
/// The volume an alarm starts from before it opens the sound
/// (sveglie-timer-ora.md, condition 11).
inline constexpr double kAlarmStartDb = -45.0;

/// Trims of two inputs, one between them and one beyond each, in dB.
inline constexpr double kRadioTrim = -3.0;
inline constexpr double kBluetoothTrim = -9.0;
inline constexpr double kBetweenTrims = -6.0;
inline constexpr double kAboveRadio = -1.0;
inline constexpr double kBelowBluetooth = -12.0;

}  // namespace dsp::test
