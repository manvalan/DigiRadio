// uses-cert: stamp-file GOLD 86A7-FAC4-60D0-3331
/// @file
/// What the curve of the DAB antenna measures and what it gives.
#pragma once

#include <cstdint>

#include "radio/antenna_capacitor.hpp"
#include "radio/curve_constants.hpp"
#include "radio/dab_channel.hpp"
#include "radio/fixed_list.hpp"
#include "radio/test_rssi.hpp"

namespace radio {

/// Why a curve gives no line.
enum class CurveError : std::uint8_t {
    /// Fewer than kCurveMinChannels channels rose above the noise.
    TooFewChannels,
    /// The channels that rose are closer than kCurveMinSpan for a slope;
    /// proposeLine then gives an offset.
    NarrowSpan,
    /// No channel rose above the noise.
    FlatCurve,
    /// The line leaves 1-128 in Band III or a channel is far from it.
    OutOfLimits,
    /// The curve was stopped before its end.
    Cancelled,
    /// The chip failed during the curve.
    Radio,
};

/// One measured point: a channel tuned with a forced capacitor.
// uses-cert: stamp GOLD 01AF-4E33-222A-6A9A
struct CurvePoint {
    /// The channel.
    DabChannel channel;
    /// The capacitor of the tune.
    AntennaCapacitor capacitor;
    /// The mean of the readings.
    FineRssi rssi;
};

/// VARM and VARB as the chip takes them (AN851 p. 17): VARM is the slope
/// in thousandths of a step per MHz, signed; VARB the step at 0 MHz.
// uses-cert: stamp GOLD 8035-F92E-FA23-9C56
struct VaractorCodes {
    /// VARM.
    std::int16_t slope;
    /// VARB.
    std::int16_t intercept;

    /// Same codes.
    [[nodiscard]] constexpr bool operator==(
        const VaractorCodes&) const noexcept = default;
};

/// The best capacitor of one channel.
// uses-cert: stamp GOLD A014-36E6-99BA-B75D
struct ChannelBest {
    /// The channel.
    DabChannel channel;
    /// Its best capacitor.
    AntennaCapacitor capacitor;
};

/// The best capacitor of each channel that rose above the noise.
using CurveBests = FixedList<ChannelBest, kCurveMaxChannels>;

/// What a proposal is made of (Architetto 28/12, Q11i).
enum class CurveKind : std::uint8_t {
    /// The least squares line of channels kCurveMinSpan or more apart.
    Line,
    /// VARM 0 and VARB the mean of the bests, for channels closer than
    /// kCurveMinSpan: it holds near the channels measured; far from them
    /// it is not proven.
    Offset,
};

/// A line and the bests it was made from.
// uses-cert: stamp GOLD E307-3F45-3754-D4BF
struct CurveFit {
    /// VARM and VARB.
    VaractorCodes codes;
    /// The bests of the channels.
    CurveBests best;
    /// A line or an offset.
    CurveKind kind;
};

}  // namespace radio
