// uses-cert: stamp-file GOLD C588-40F8-579B-4279
/// @file
/// The position is fixed point, 32 bits of fraction, so that the blocks can
/// be cut anywhere without rounding differently. Under kPhaseOne an output
/// frame is due between the second and the third of the window; from
/// kPhaseOne on, the next input frame is.

#include "stream/resampler.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace stream {

namespace {

using Points = std::array<float, kInterpolatorTaps>;

/// The cubic through the second and third point, at t between 0 and 1.
// uses-cert: stamp GOLD F95F-F704-F62C-813A
float hermite(const Points& x, float t) noexcept
{
    const float slope = kHermiteHalf * (x[2] - x[0]);
    const float bend = x[0] - kHermiteFiveHalves * x[1] + 2.0F * x[2] -
                       kHermiteHalf * x[std::size(x) - 1];
    const float twist = kHermiteHalf * (x[std::size(x) - 1] - x[0]) +
                        kHermiteThreeHalves * (x[1] - x[2]);
    return ((twist * t + bend) * t + slope) * t + x[1];
}

/// The nearest sample of 16 bits; the cubic may overshoot the range.
// uses-cert: stamp GOLD 0D64-A7E7-15EA-AC43
std::int16_t toSample(float value) noexcept
{
    using Limits = std::numeric_limits<std::int16_t>;
    return static_cast<std::int16_t>(std::clamp(
        std::lround(value), static_cast<long>(Limits::min()),
        static_cast<long>(Limits::max())));
}

}  // namespace

// uses-cert: stamp GOLD D0FB-336B-0BFE-CC4F
Resampler::Resampler(const PcmFormat& format) noexcept : format_(format)
{
    correct(DriftPpm::clamped(core::Deviation<core::ppm>(0)));
}

// uses-cert: stamp GOLD 132D-9868-7758-D67C
void Resampler::correct(DriftPpm trim) noexcept
{
    const std::uint64_t nominal =
        static_cast<std::uint64_t>(format_.rate.value().value()) *
        kPhaseOne / static_cast<std::uint64_t>(kOutputRate.value());
    step_ = nominal * static_cast<std::uint64_t>(kPpmWhole) /
            static_cast<std::uint64_t>(kPpmWhole + trim.value().value());
}

// uses-cert: stamp GOLD E2A3-7716-7EB4-6585
void Resampler::convert(std::span<const std::int16_t>& in,
                        std::span<StereoFrame>& room) noexcept
{
    const std::size_t channels = format_.channels.value();
    while (true) {
        if (phase_ >= kPhaseOne) {
            if (in.size() < channels) {
                return;
            }
            takeFrame(in);
        } else if (room.empty()) {
            return;
        } else {
            room.front() = interpolated();
            room = room.subspan(1);
            phase_ += step_;
        }
    }
}

// uses-cert: stamp GOLD D5C6-0A8E-EC8E-53D0
void Resampler::takeFrame(std::span<const std::int16_t>& in) noexcept
{
    const std::size_t channels = format_.channels.value();
    std::shift_left(window_.begin(), window_.end(), 1);
    window_.back() = StereoFrame{in.front(), in[channels - 1]};
    in = in.subspan(channels);
    phase_ -= kPhaseOne;
}

// uses-cert: stamp GOLD 4969-A52A-EFBB-CCF2
StereoFrame Resampler::interpolated() const noexcept
{
    const float t =
        static_cast<float>(phase_) / static_cast<float>(kPhaseOne);
    Points left{};
    Points right{};
    std::ranges::transform(window_, left.begin(), &StereoFrame::left);
    std::ranges::transform(window_, right.begin(), &StereoFrame::right);
    return {toSample(hermite(left, t)), toSample(hermite(right, t))};
}

}  // namespace stream
