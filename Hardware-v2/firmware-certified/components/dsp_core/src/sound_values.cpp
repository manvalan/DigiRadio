// uses-cert: stamp-file GOLD 2612-E1CB-B258-DEA5
/// @file
/// Ranged values of the image and path commands.

#include "dsp/sound_values.hpp"

#include "dsp/path_constants.hpp"

namespace dsp {

namespace {

/// True inside the closed range; false for NaN.
// uses-cert: stamp GOLD 1F5F-7FB7-81D2-EC71
bool within(double value, const ValueRange& range)
{
    return value >= range.lowest && value <= range.highest;
}

}  // namespace

// uses-cert: stamp GOLD A84A-6951-8555-BADC
std::expected<Balance, DspError> Balance::make(double side)
{
    if (!within(side, kBalanceRange)) {
        return std::unexpected(DspError::BadArgument);
    }
    return Balance{side};
}

// uses-cert: stamp GOLD F5AA-DE51-44BE-CF79
std::expected<StereoWidth, DspError> StereoWidth::make(double factor)
{
    if (!within(factor, kWidthRange)) {
        return std::unexpected(DspError::BadArgument);
    }
    return StereoWidth{factor};
}

// uses-cert: stamp GOLD E9FA-F7B8-B23D-E074
std::expected<TrimGain, DspError> TrimGain::make(double decibels)
{
    if (!within(decibels, kTrimRangeDb)) {
        return std::unexpected(DspError::BadArgument);
    }
    return TrimGain{decibels};
}

// uses-cert: stamp GOLD DC70-B97B-C6BF-2A45
std::expected<DuckDepth, DspError> DuckDepth::make(double decibels)
{
    if (!within(decibels, kDuckRangeDb)) {
        return std::unexpected(DspError::BadArgument);
    }
    return DuckDepth{decibels};
}

// uses-cert: stamp GOLD F35C-F96F-7DC3-3D1A
std::expected<ToslinkDelay, DspError> ToslinkDelay::make(
    std::chrono::milliseconds time)
{
    if (time < std::chrono::milliseconds{0} || time > kToslinkDelayMax) {
        return std::unexpected(DspError::BadArgument);
    }
    return ToslinkDelay{time};
}

// uses-cert: stamp GOLD 20EB-509A-E886-B2D6
std::int32_t ToslinkDelay::samples() const noexcept
{
    return static_cast<std::int32_t>(time_.count()) * kSamplesPerMs;
}

}  // namespace dsp
