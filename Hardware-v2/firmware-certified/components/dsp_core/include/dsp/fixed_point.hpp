// uses-cert: stamp-file GOLD 27FF-0EDF-7174-6A91
/// @file
/// Signed 8.24 fixed point of the ADAU1452 parameter cells.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/dsp_constants.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp {

/// Converts a linear value to 8.24, rounding to nearest. Values beyond
/// -128 .. 128 - 2^-24 saturate; NaN and infinity are a bad argument.
[[nodiscard]] std::expected<std::int32_t, DspError> toFixed824(double linear);

/// Value held by an 8.24 word.
[[nodiscard]] double fromFixed824(std::int32_t raw);

/// Converts a gain in dB to the linear 8.24 word. NaN, infinity and gains
/// above kMaxGainDb are a bad argument: a gain is never clamped silently.
[[nodiscard]] std::expected<std::int32_t, DspError> gainDbToFixed824(
    double db);

}  // namespace dsp
