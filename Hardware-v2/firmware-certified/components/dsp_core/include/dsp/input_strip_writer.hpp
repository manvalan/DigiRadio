// uses-cert: stamp-file GOLD 8DE2-165F-6E06-EDF8
/// @file
/// Writes the input strips of the v6 mixer and the headroom of their sum.
#pragma once

#include <expected>
#include <span>

#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/gain_glide.hpp"
#include "dsp/mix_strips.hpp"
#include "dsp/mixer_types.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp::mixer {

/// Writes InVol, InMute and MixHeadroom. It reads nothing back: the caller
/// says which values the chip holds. The first error ends a command.
// uses-cert: stamp GOLD 6B35-A5D2-4856-0BCE
class InputStripWriter {
public:
    /// Uses both, which must outlive this object.
    // uses-cert: stamp GOLD AA5D-2978-81A2-986D
    InputStripWriter(SafeloadWriter& writer, IDspDelay& delay) noexcept
        : writer_(writer), delay_(delay), glide_(writer, delay) {}

    /// The way of one input from a gain to another, for glide().
    [[nodiscard]] static GainLane lane(
        MixerInput input, ChannelGain from, ChannelGain to);

    /// Takes the input from the strip it holds to the wanted one: a mute
    /// that closes goes first, one that opens goes last.
    [[nodiscard]] std::expected<void, DspError> write(MixerInput input,
        const InputStrip& held, const InputStrip& wanted);

    /// Steps the gain of the input; a failure tells how far it came.
    [[nodiscard]] std::expected<void, GlideFailure> level(
        MixerInput input, ChannelGain from, ChannelGain to);

    /// Writes the mute; a mute that closes is waited for.
    [[nodiscard]] std::expected<void, DspError> mute(
        MixerInput input, MuteState state);

    /// Writes the room kept ahead of the sum.
    [[nodiscard]] std::expected<void, DspError> headroom(Headroom room);

    /// Steps several inputs together; see GainGlide::run.
    [[nodiscard]] std::expected<void, DspError> glide(
        std::span<GainLane> lanes);

private:
    SafeloadWriter& writer_;
    IDspDelay& delay_;
    GainGlide glide_;
};

}  // namespace dsp::mixer
