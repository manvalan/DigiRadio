// uses-cert: stamp-file GOLD 34A1-09F7-B9FF-458A
/// @file
/// Ranged values of the image and path commands.

#include "dsp/sound_values.hpp"

#include "dsp/path_constants.hpp"

namespace dsp {

namespace {

/// True inside the closed range; false for NaN.
// uses-cert: stamp GOLD 01BB-FD0D-607A-C2C2
bool within(double value, const ValueRange& range)
{
    return value >= range.lowest && value <= range.highest;
}

}  // namespace

// uses-cert: stamp GOLD 553E-D617-E04F-1819
std::expected<Balance, DspError> Balance::make(double side)
{
    if (!within(side, kBalanceRange)) {
        return std::unexpected(DspError::BadArgument);
    }
    return Balance{side};
}

// uses-cert: stamp GOLD A1FF-E4F0-7CB8-455B
std::expected<StereoWidth, DspError> StereoWidth::make(double factor)
{
    if (!within(factor, kWidthRange)) {
        return std::unexpected(DspError::BadArgument);
    }
    return StereoWidth{factor};
}

// uses-cert: stamp GOLD BE5A-1B60-099F-51A9
std::expected<TrimGain, DspError> TrimGain::make(double decibels)
{
    if (!within(decibels, kTrimRangeDb)) {
        return std::unexpected(DspError::BadArgument);
    }
    return TrimGain{decibels};
}

// uses-cert: stamp GOLD 924F-1857-915B-159B
std::expected<DuckDepth, DspError> DuckDepth::make(double decibels)
{
    if (!within(decibels, kDuckRangeDb)) {
        return std::unexpected(DspError::BadArgument);
    }
    return DuckDepth{decibels};
}

// uses-cert: stamp GOLD 6690-819B-C45F-0B8E
std::expected<ToslinkDelay, DspError> ToslinkDelay::make(
    std::chrono::milliseconds time)
{
    if (time < std::chrono::milliseconds{0} || time > kToslinkDelayMax) {
        return std::unexpected(DspError::BadArgument);
    }
    return ToslinkDelay{time};
}

// uses-cert: stamp GOLD 671E-781F-3731-50FC
std::int32_t ToslinkDelay::samples() const noexcept
{
    return static_cast<std::int32_t>(time_.count()) * kSamplesPerMs;
}

}  // namespace dsp
