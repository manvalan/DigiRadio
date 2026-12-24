// uses-cert: stamp-file GOLD 87F4-960F-E2E6-6C85
/// @file
/// The sound profile of a source over the DSP task.
#pragma once

#include <expected>

#include "dsp/audio_mailbox.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp/dsp_error.hpp"
#include "svc/sound_profile_sink.hpp"

namespace dsp_ports {

/// Writes a whole profile with one command of the DSP task, so there is one
/// wait, of at most kProfileCommandTimeout. It reaches only the mailbox and
/// the published status, never the bus nor the source selector, whose mutex
/// the caller holds.
// uses-cert: stamp GOLD 609B-2A81-54D1-4483
class SoundProfileSinkAdapter final : public svc::ISoundProfileSink {
public:
    /// Mailbox and snapshot of the DSP task must outlive the adapter.
    // uses-cert: stamp GOLD 2C49-C690-3196-4BF9
    SoundProfileSinkAdapter(dsp::AudioMailbox& mailbox,
                            const dsp::AudioSnapshot& snapshot) noexcept
        : mailbox_(mailbox), snapshot_(snapshot) {}

    /// Nothing is sent without the supply (AnalogOff), to a DSP that is not
    /// running (NotReady) or for a profile it cannot hold (Rejected). After
    /// Failed or Timeout the chip may hold a part of the profile: applying
    /// it again writes what is missing.
    [[nodiscard]] std::expected<void, svc::SinkError> apply(
        svc::ProfiledSource source,
        const core::SoundProfile& profile) override;

private:
    [[nodiscard]] std::expected<void, svc::SinkError> ready() const;
    [[nodiscard]] std::expected<void, svc::SinkError> send(
        const dsp::ApplySourceSound& command);
    [[nodiscard]] svc::SinkError failureOf(dsp::DspError cause) const;

    dsp::AudioMailbox& mailbox_;
    const dsp::AudioSnapshot& snapshot_;
};

}  // namespace dsp_ports
