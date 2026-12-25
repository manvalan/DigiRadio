// uses-cert: stamp-file GOLD B4C3-8202-D989-6C47
/// @file
/// Volumes of the tests of the gate of the sound, in dB.
#pragma once

namespace dsp::test {

/// The volume of the chip in the tests of the rule, and around it.
inline constexpr double kGateNow = -20.0;
inline constexpr double kGateLower = -21.0;
inline constexpr double kGateHigher = -19.0;
/// The trim of the inputs in the tests of the rule, and around it.
inline constexpr double kGateTrimNow = -6.0;
inline constexpr double kGateTrimLower = -7.0;
inline constexpr double kGateTrimHigher = -5.0;
/// Below and above the start volume of the bench.
inline constexpr double kBelowStart = -12.0;
inline constexpr double kAboveStart = -3.0;

}  // namespace dsp::test
