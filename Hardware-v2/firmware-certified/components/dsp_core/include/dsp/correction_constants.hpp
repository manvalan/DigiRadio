// uses-cert: stamp-file GOLD 8632-C55E-DCB2-0A6C
/// @file
/// Limits of the speaker correction. Values only: no function lives here.
#pragma once

#include <cstddef>
#include <cstdint>

namespace dsp {

/// How far inside the unit circle the triangle test keeps the poles of an
/// imported stage: a few steps of 8.24, so that rounding cannot put a pole on
/// the circle, and far below what a 20 Hz filter needs (about 7e-6).
constexpr double kPoleMargin = 2.0e-7;

/// Stages of the correction of the speaker output (OutEQ_BT).
constexpr std::uint8_t kSpeakerCorrectionStages = 8;

/// Stages of the correction of each other output (OutEQ_TOS, OutEQ_ESP).
constexpr std::uint8_t kLineCorrectionStages = 4;

/// Stages a correction has room for: those of the longest output.
constexpr std::size_t kMaxCorrectionStages = kSpeakerCorrectionStages;

}  // namespace dsp
