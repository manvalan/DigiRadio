// uses-cert: stamp-file GOLD 5906-81F7-FE2F-EF98
/// @file
/// Writes the output strips of the v6 mixer. Their power is not its job.
#pragma once

#include <expected>

#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/gain_glide.hpp"
#include "dsp/mix_strips.hpp"
#include "dsp/mixer_types.hpp"
#include "dsp/routing_matrix.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/speaker_level_port.hpp"

namespace dsp::mixer {

/// What the writer of the outputs uses. All must outlive it.
// uses-cert: stamp GOLD 30C7-6FB5-FAA0-DC6F
struct OutputStripPorts {
    /// Writer of the cells.
    SafeloadWriter& writer;
    /// Waits for steps and mutes.
    IDspDelay& delay;
    /// Owner of the speaker volume.
    ISpeakerLevel& speaker;
};

/// Writes level, mute and matrix of an output. It reads nothing back. The
/// first error ends a command.
// uses-cert: stamp GOLD 2F8E-2307-4D14-5E38
class OutputStripWriter {
public:
    /// Uses the ports.
    // uses-cert: stamp GOLD A544-2BE1-614E-8B42
    explicit OutputStripWriter(OutputStripPorts ports) noexcept
        : ports_(ports), glide_(ports.writer, ports.delay) {}

    /// Takes the output to a gain. The speaker goes to its owner, which
    /// knows where it is; a gain outside core::VolumeRange is a bad
    /// argument. The others are stepped from the gain they hold.
    [[nodiscard]] std::expected<void, DspError> level(
        MixerOutput output, ChannelGain from, ChannelGain to);

    /// Writes the mute; a mute that closes is waited for.
    [[nodiscard]] std::expected<void, DspError> mute(
        MixerOutput output, MuteState state);

    /// Writes the four cross gains in one safeload. They change at once: the
    /// output must be muted around it, as scene::transition orders.
    [[nodiscard]] std::expected<void, DspError> routing(
        MixerOutput output, const StereoCross& cross);

private:
    OutputStripPorts ports_;
    GainGlide glide_;
};

}  // namespace dsp::mixer
