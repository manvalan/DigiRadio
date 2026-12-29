// uses-cert: stamp-file GOLD C7BA-5E0E-5C97-BF0C
/// @file
/// The curve of the DAB antenna as numbers: best capacitors, the line
/// through them and its limits. Pure functions: no state, no chip.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "radio/curve_types.hpp"

namespace radio {

/// The best capacitor of the points of one channel, ordered by capacitor:
/// the centre of the run of points within kCurvePlateau of the first
/// maximum, which holes of up to kCurvePlateauGap points below do not end.
/// FlatCurve when the curve rises less than kCurveMinRise.
[[nodiscard]] std::expected<AntennaCapacitor, CurveError> bestCapacitor(
    std::span<const CurvePoint> points) noexcept;

/// The least squares line through the bests (the line through two of
/// them). When it leaves kVaractorMin..kVaractorMax at one end of the band,
/// the least squares line through that end, kCurvePinMargin inside the
/// limit. TooFewChannels below kCurveMinChannels, NarrowSpan when they are
/// closer than kCurveMinSpan, OutOfLimits when a code does not fit or the
/// line leaves the band at both ends.
[[nodiscard]] std::expected<VaractorCodes, CurveError> fitLine(
    const CurveBests& bests) noexcept;

/// VARM 0 and VARB the mean of the bests, rounded to the nearest step
/// (a half up): the offset of channels too close for a slope.
/// TooFewChannels below kCurveMinChannels.
[[nodiscard]] std::expected<VaractorCodes, CurveError> fitOffset(
    const CurveBests& bests) noexcept;

/// OutOfLimits unless the line fits the band and every best is within
/// kCurveResidual of it.
[[nodiscard]] std::expected<void, CurveError> checkLine(
    VaractorCodes codes, const CurveBests& bests) noexcept;

/// Whether the line gives kVaractorMin to kVaractorMax from 5A to 13F.
[[nodiscard]] bool fitsTheBand(VaractorCodes codes) noexcept;

/// The capacitor the line gives at a frequency, rounded.
[[nodiscard]] std::int32_t capacitorAt(
    VaractorCodes codes, core::Frequency<core::kHz> at) noexcept;

/// The checked proposal of points grouped by channel: FlatCurve when no
/// channel rose; else the line of fitLine (kind Line) or, when the channels
/// are closer than kCurveMinSpan, the offset of fitOffset (kind Offset);
/// either checked by checkLine.
[[nodiscard]] std::expected<CurveFit, CurveError> proposeLine(
    std::span<const CurvePoint> points) noexcept;

}  // namespace radio
