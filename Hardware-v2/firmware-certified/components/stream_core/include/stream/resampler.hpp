// uses-cert: stamp-file GOLD 0D20-DD2A-8619-E962
/// @file
/// From the rate of a stream to the 48 kHz of the DSP.
#pragma once

#include <array>
#include <cstdint>
#include <span>

#include "stream/pcm_frame.hpp"
#include "stream/stream_constants.hpp"
#include "stream/stream_values.hpp"

namespace stream {

/// The layout of the decoded samples.
// uses-cert: stamp GOLD 354B-2E9A-6C95-572E
struct PcmFormat {
    /// Frames per second.
    SampleRate rate;
    /// Interleaved channels in the input.
    ChannelCount channels;
};

/// Cubic Hermite (Catmull-Rom) interpolator in Farrow form, stereo out.
/// It goes through the input samples and keeps the slope continuous; at
/// 48 kHz, as long as no trim moved the position, the output is the input
/// bit for bit, two frames late to come out. It keeps its state between
/// calls; a new format asks for a new object.
// uses-cert: stamp GOLD D33A-2A71-CDF9-17C0
class Resampler {
public:
    /// A resampler for this input.
    explicit Resampler(const PcmFormat& format) noexcept;

    /// The correction of the drift from here on; a positive one gives more
    /// output for the same input.
    void correct(DriftPpm trim) noexcept;

    /// Converts until in holds no whole frame or room is full; both are
    /// left with what was not used.
    void convert(std::span<const std::int16_t>& in,
                 std::span<StereoFrame>& room) noexcept;

private:
    void takeFrame(std::span<const std::int16_t>& in) noexcept;
    [[nodiscard]] StereoFrame interpolated() const noexcept;

    PcmFormat format_;
    std::uint64_t step_ = 0;
    std::uint64_t phase_ = kPrimingFrames * kPhaseOne;
    std::array<StereoFrame, kInterpolatorTaps> window_{};
};

}  // namespace stream
