// uses-cert: stamp-file GOLD 3189-64E1-8378-BCED
/// @file
/// Design of the biquad filters of the parametric EQ. Pure arithmetic.
#pragma once

namespace dsp {

/// Coefficients normalised by a0, in the sign convention of the program:
/// y = b0 x + b1 x1 + b2 x2 + a1 y1 + a2 y2.
// uses-cert: stamp GOLD A227-AE53-B219-742C
struct Biquad {
    /// Weight of the input.
    double b0;
    /// Weight of the input one sample ago.
    double b1;
    /// Weight of the input two samples ago.
    double b2;
    /// Weight of the output one sample ago, added.
    double a1;
    /// Weight of the output two samples ago, added.
    double a2;
};

/// Peaking filter of the RBJ Audio EQ Cookbook. A gain of 0 dB gives the
/// identity. The arguments are taken as given: EqBandSetting validates them.
[[nodiscard]] Biquad peaking(
    double sampleRateHz, double centerHz, double q, double gainDb);

}  // namespace dsp
