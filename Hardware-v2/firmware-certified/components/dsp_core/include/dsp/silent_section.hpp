// uses-cert: stamp-file GOLD F348-9234-BECE-4E48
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

/// Runs a write with the source muted. The mute the user asked is kept. When
/// the write fails the source stays muted, as if the user had asked, until
/// an unmute command: a half-written setting is never let through.
// uses-cert: stamp GOLD A1BB-ACDE-E624-1B33
class SilentSection {
public:
    /// All three must outlive this object.
    // uses-cert: stamp GOLD 7732-0192-BF93-5965
    SilentSection(SafeloadWriter& writer, IDspDelay& delay,
                  AudioControls& controls) noexcept
        : writer_(writer), delay_(delay), controls_(controls) {}

    /// Mutes, waits for the slew, writes and lets the source through again.
    /// The first failure is returned.
    template <std::invocable Write>
    // uses-cert: stamp GOLD 336D-EC90-AF9D-6ECD
    [[nodiscard]] std::expected<void, DspError> run(Write write)
    {
        const auto done = close().and_then(write);
        if (!done) {
            keepMuted();
            return done;
        }
        return reopen();
    }

private:
    std::expected<void, DspError> close();
    std::expected<void, DspError> reopen();
    void keepMuted();

    SafeloadWriter& writer_;
    IDspDelay& delay_;
    AudioControls& controls_;
};

}  // namespace dsp
