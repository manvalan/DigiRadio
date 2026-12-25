// uses-cert: stamp-file GOLD C696-04B0-9C98-F19A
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

}  // namespace dsp::test
