// uses-cert: stamp-file GOLD 0100-F3ED-AC04-6841
/// @file
/// Audio control of the HTTP layer over the DSP task.
#pragma once

#include <expected>

#include "api/audio_control.hpp"
#include "dsp/audio_command.hpp"
#include "dsp/audio_mailbox.hpp"
#include "dsp/audio_settings.hpp"
#include "dsp/audio_snapshot.hpp"

namespace dsp_ports {

/// Reads the published status and commands the DSP task. It never touches
/// the bus. A change of source is written with no mute around it and is not
/// told to svc::SourceSelector.
// uses-cert: stamp GOLD 3740-243B-E35E-4C03
class AudioControlAdapter final : public api::IAudioControl {
public:
    /// Both must outlive the adapter.
    // uses-cert: stamp GOLD D813-B1D0-5CCD-1F6B
    AudioControlAdapter(dsp::AudioMailbox& mailbox,
                        const dsp::AudioSnapshot& snapshot) noexcept
        : mailbox_(mailbox), snapshot_(snapshot) {}

    /// The status published last: AnalogOff without the supply, NotBooted
    /// while the chip does not run, Unavailable when its audio is unknown.
    [[nodiscard]] std::expected<api::AudioProfileView, api::PortFailure>
    profile() const override;

    /// Sets source and volume of the running chip; anything the device
    /// cannot do is Rejected before a command is sent. It persists nothing:
    /// that belongs to the services. It blocks for up to two commands, and
    /// when the second fails the first stays applied.
    [[nodiscard]] std::expected<void, api::PortFailure> apply(
        const api::AudioProfileView& profile) override;

private:
    [[nodiscard]] std::expected<dsp::AudioSettings, api::PortFailure>
    current() const;
    std::expected<void, api::PortFailure> select(
        dsp::SourceIndex from, dsp::SourceIndex to);
    std::expected<void, api::PortFailure> send(dsp::AudioCommand command);

    dsp::AudioMailbox& mailbox_;
    const dsp::AudioSnapshot& snapshot_;
};

}  // namespace dsp_ports
