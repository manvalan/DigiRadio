// uses-cert: stamp-file GOLD 68C6-D2A4-982A-CC8A
/// @file
/// Audio control of the HTTP layer over the DSP task.
#pragma once

#include <chrono>
#include <expected>

#include "api/audio_control.hpp"
#include "dsp/audio_command.hpp"
#include "dsp/audio_mailbox.hpp"
#include "dsp/audio_settings.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp_ports/sound_section.hpp"

namespace dsp_ports {

/// Reads the published status and commands the DSP task; the equalizer is the
/// sound section's and the enhancement levels are those read from the chip,
/// which a profile cannot change yet. It never touches the bus. A change of
/// source is written with no mute around it and is not told to
/// svc::SourceSelector.
// uses-cert: stamp GOLD CB5E-D380-331C-6AF1
class AudioControlAdapter final : public api::IAudioControl {
public:
    /// All three must outlive the adapter.
    // uses-cert: stamp GOLD 5D50-F8B1-7180-36C4
    AudioControlAdapter(dsp::AudioMailbox& mailbox,
                        const dsp::AudioSnapshot& snapshot,
                        ISoundSection& sound) noexcept
        : mailbox_(mailbox), snapshot_(snapshot), sound_(sound) {}

    /// The status published last: AnalogOff without the supply, NotBooted
    /// while the chip does not run, Unavailable when its audio is unknown.
    [[nodiscard]] std::expected<api::AudioProfileView, api::PortFailure>
    profile() const override;

    /// Sets sound, source and volume of the running chip, in this order;
    /// anything the device cannot do is Rejected before a command is sent.
    /// It persists nothing: that belongs to the services. It blocks for up to
    /// three commands, within the reply time of the port; when one fails,
    /// those before it stay applied and those after it are not sent.
    [[nodiscard]] std::expected<void, api::PortFailure> apply(
        const api::AudioProfileView& profile) override;

private:
    [[nodiscard]] std::expected<dsp::AudioSettings, api::PortFailure>
    current() const;
    std::expected<void, api::PortFailure> select(
        dsp::SourceIndex from, dsp::SourceIndex to);
    std::expected<void, api::PortFailure> send(
        dsp::AudioCommand command, std::chrono::milliseconds wait);
    [[nodiscard]] std::expected<SoundView, api::PortFailure> soundNow() const;
    std::expected<void, api::PortFailure> applySound(
        const api::AudioProfileView& profile);

    dsp::AudioMailbox& mailbox_;
    const dsp::AudioSnapshot& snapshot_;
    ISoundSection& sound_;
};

}  // namespace dsp_ports
