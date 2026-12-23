// uses-cert: stamp-file GOLD 4CA4-94C8-4EDE-B711
/// @file
/// Writes that must not be heard, made under the source mute.
#pragma once

#include <concepts>
#include <expected>

#include "dsp/audio_controls.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// Runs a write with the source muted. The mute it puts on is taken off on
/// the way out, whether the write was done or not: a setting that could not
/// be written must not leave the radio silent. A mute the user asked for is
/// kept. The caller keeps the failure and may write again.
// uses-cert: stamp GOLD CC56-A862-944A-D891
class SilentSection {
public:
    /// All three must outlive this object.
    // uses-cert: stamp GOLD 20E2-3488-B4A2-54E9
    SilentSection(SafeloadWriter& writer, IDspDelay& delay,
                  AudioControls& controls) noexcept
        : writer_(writer), delay_(delay), controls_(controls) {}

    /// Mutes, waits for the slew, writes and lets the source through again.
    /// The first failure is returned.
    template <std::invocable Write>
    // uses-cert: stamp GOLD 4A84-7FD1-7B55-BD9C
    [[nodiscard]] std::expected<void, DspError> run(Write write)
    {
        const auto done = close().and_then(write);
        const auto opened = reopen();
        // The failure of the write is the one to tell.
        return done ? opened : done;
    }

private:
    std::expected<void, DspError> close();
    std::expected<void, DspError> reopen();

    SafeloadWriter& writer_;
    IDspDelay& delay_;
    AudioControls& controls_;
};

}  // namespace dsp
