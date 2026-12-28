// uses-cert: stamp-file GOLD BEE3-D11C-129F-1E9E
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
    /// The channels that rose are closer than kCurveMinSpan.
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

/// A line and the bests it was made from.
// uses-cert: stamp GOLD 35D3-83F9-A06A-5AF5
struct CurveFit {
    /// VARM and VARB.
    VaractorCodes codes;
    /// The bests of the channels.
    CurveBests best;
};

}  // namespace radio
