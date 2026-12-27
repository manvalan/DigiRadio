// uses-cert: stamp-file GOLD 6EF1-C751-3A2E-CB85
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
#include "dsp_ports/profile_mapping.hpp"
#include "dsp_ports/sound_section.hpp"
#include "svc/chosen_source.hpp"

namespace dsp_ports {

/// Reads the published status and commands the DSP task; the equalizer is the
/// sound section's and the enhancement levels are those read from the chip,
/// which a profile cannot change yet. It never touches the bus. The source
/// shown is the chosen one, not what the mixer has open. A change of source
/// is written with no mute around it and is not told to svc::SourceSelector.
// uses-cert: stamp GOLD F4C0-39A8-5420-1DF7
class AudioControlAdapter final : public api::IAudioControl {
public:
    /// All four must outlive the adapter.
    // uses-cert: stamp GOLD CC12-0105-12FE-9C54
    AudioControlAdapter(dsp::AudioMailbox& mailbox,
                        const dsp::AudioSnapshot& snapshot,
                        ISoundSection& sound,
                        const svc::IChosenSource& chosen) noexcept
        : mailbox_(mailbox), snapshot_(snapshot), sound_(sound),
          chosen_(chosen) {}

    /// The status published last: AnalogOff without the supply, NotBooted
    /// while the chip does not run, Unavailable when its audio is unknown.
    [[nodiscard]] std::expected<api::AudioProfileView, api::PortFailure>
    profile() const override;

    /// Sets sound, source and volume of the running chip, in this order;
    /// anything the device cannot do is Rejected before a command is sent.
    /// It persists nothing: that belongs to the services. It blocks for up to
    /// three commands, within the reply time of the port; when one fails,
    /// those before it stay applied and those after it are not sent. Curve
    /// bands that answer late are looked for only when the request keeps
    /// the source, both here and in what follows (confirmPatienceFor).
    [[nodiscard]] std::expected<void, api::PortFailure> applyEndingOn(
        const api::AudioProfileView& profile,
        api::SourceAfter after) override;

private:
    [[nodiscard]] std::expected<dsp::AudioSettings, api::PortFailure>
    current() const;
    std::expected<void, api::PortFailure> select(const SourceRoute& route);
    std::expected<void, api::PortFailure> send(
        dsp::AudioCommand command, std::chrono::milliseconds wait);
    [[nodiscard]] std::expected<SoundView, api::PortFailure> soundNow() const;
    std::expected<void, api::PortFailure> applySound(
        const api::AudioProfileView& profile,
        std::chrono::milliseconds patience);

    dsp::AudioMailbox& mailbox_;
    const dsp::AudioSnapshot& snapshot_;
    ISoundSection& sound_;
    const svc::IChosenSource& chosen_;
};

}  // namespace dsp_ports
