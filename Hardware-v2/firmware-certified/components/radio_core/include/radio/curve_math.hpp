// uses-cert: stamp-file GOLD B4FE-47DE-C0A3-67E6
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
/// the centre of the run of points within kCurvePlateau of the maximum.
/// FlatCurve when the curve rises less than kCurveMinRise.
[[nodiscard]] std::expected<AntennaCapacitor, CurveError> bestCapacitor(
    std::span<const CurvePoint> points) noexcept;

/// The least squares line through the bests (the line through two of
/// them). TooFewChannels below kCurveMinChannels, NarrowSpan when they are
/// closer than kCurveMinSpan, OutOfLimits when a code does not fit.
[[nodiscard]] std::expected<VaractorCodes, CurveError> fitLine(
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

/// The checked line of points grouped by channel: FlatCurve when no
/// channel rose, otherwise as fitLine and checkLine.
[[nodiscard]] std::expected<CurveFit, CurveError> proposeLine(
    std::span<const CurvePoint> points) noexcept;

}  // namespace radio
