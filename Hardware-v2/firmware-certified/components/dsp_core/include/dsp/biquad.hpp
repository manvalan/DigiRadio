// uses-cert: stamp-file GOLD 65FA-895A-7A56-4E68
/// @file
/// Design of the biquad filters of the parametric EQ and their response. Pure
/// arithmetic.
#pragma once

#include "core/quantity.hpp"

namespace dsp {

/// Coefficients normalised by a0, in the sign convention of the program:
/// y = b0 x + b1 x1 + b2 x2 + a1 y1 + a2 y2.
// uses-cert: stamp GOLD E455-36A1-CB58-7BC6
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

/// A frequency a response is read at, in hertz; it need not be whole.
// uses-cert: stamp GOLD 97DA-B060-2EC5-DC1F
struct ProbeFrequency {
    /// The hertz.
    double hertz;
};

/// A gain read off a response.
// uses-cert: stamp GOLD 96D9-E1D1-36A4-E137
struct ResponseGain {
    /// In dB.
    double decibels;
};

/// |H| of the filter at that frequency and sample rate, the feedback being
/// added as the program does.
[[nodiscard]] ResponseGain responseAt(const Biquad& filter,
                                      ProbeFrequency at,
                                      core::Frequency<core::Hz> sampleRate);

/// Peaking filter of the RBJ Audio EQ Cookbook. A gain of 0 dB gives the
/// identity. The arguments are taken as given: EqBandSetting validates them.
[[nodiscard]] Biquad peaking(
    double sampleRateHz, double centerHz, double q, double gainDb);

}  // namespace dsp
