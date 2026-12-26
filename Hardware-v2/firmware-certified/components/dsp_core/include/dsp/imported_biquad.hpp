// uses-cert: stamp-file GOLD 14F0-2B5F-7C2C-45BB
/// @file
/// A stage as a room-correction tool gives it, and its way into this code.
/// Pure functions.
#pragma once

#include <expected>

#include "dsp/biquad.hpp"
#include "dsp/biquad_coeffs.hpp"

namespace dsp {

/// Coefficients normalised by a0 in the text-book form, the feedback being
/// SUBTRACTED: y = b0 x + b1 x1 + b2 x2 - a1 y1 - a2 y2. Deliberately not a
/// Biquad, so that the two conventions cannot be mixed up.
// uses-cert: stamp GOLD 1DB1-3F9D-BEB3-234E
struct ImportedBiquad {
    /// Weight of the input.
    double b0;
    /// Weight of the input one sample ago.
    double b1;
    /// Weight of the input two samples ago.
    double b2;
    /// Weight of the output one sample ago, subtracted.
    double a1;
    /// Weight of the output two samples ago, subtracted.
    double a2;
};

/// The same filter in the convention of the program: a1 and a2 change sign.
[[nodiscard]] Biquad programBiquad(const ImportedBiquad& imported);

/// The words of the imported stage, or why it cannot run.
[[nodiscard]] std::expected<BiquadCoeffs, CoeffError> importCoeffs(
    const ImportedBiquad& imported);

}  // namespace dsp
