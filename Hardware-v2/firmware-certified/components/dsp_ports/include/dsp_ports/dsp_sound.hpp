// uses-cert: stamp-file GOLD 9732-AEB7-4905-A9B6
/// @file
/// Equalizer of the audio profile over the DSP task.
#pragma once

#include <cstddef>
#include <expected>

#include "api/port_failure.hpp"
#include "dsp/audio_mailbox.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp/sound_settings.hpp"
#include "dsp_ports/factory_sound.hpp"
#include "dsp_ports/sound_section.hpp"

namespace dsp_ports {

/// The writable sound section: bands from dsp::kEqFirstProfileStage on can be
/// changed; the high pass and the enhancements stay those of the program. A
/// band sent as the program ships it is the program's own filter.
// uses-cert: stamp GOLD 5D4A-FFB8-A690-45F9
class DspSound final : public ISoundSection {
public:
    /// Mailbox and snapshot of the DSP task must outlive the section.
    // uses-cert: stamp GOLD 01B6-1917-37BB-1063
    DspSound(dsp::AudioMailbox& mailbox,
             const dsp::AudioSnapshot& snapshot) noexcept
        : mailbox_(mailbox), snapshot_(snapshot) {}

    /// The sound wanted of the chip, as last published.
    [[nodiscard]] std::expected<SoundView, api::PortFailure> current()
        const override;

    /// Rejected, with nothing sent, for a change of the high pass or of the
    /// enhancements and for a band outside the limits of the EQ. A sound
    /// already wanted sends nothing. It blocks for one command at most
    /// kCurveCommandTimeout and the patience after it: a command that answers
    /// late succeeds if the bands are published within it, and never with no
    /// patience. Bands already published by another command hide a late
    /// failure; a later command that changes the curve before ours is seen
    /// makes it time out.
    [[nodiscard]] std::expected<void, api::PortFailure> apply(
        const SoundView& sound, std::chrono::milliseconds patience) override;

private:
    [[nodiscard]] std::expected<dsp::ProfileBands, api::PortFailure> bandsOf(
        const SoundView& sound);
    [[nodiscard]] std::expected<dsp::EqStageSetting, api::PortFailure>
    settingOf(std::size_t band, const api::EqBandView& asked);
    [[nodiscard]] std::expected<void, api::PortFailure> send(
        const dsp::ProfileBands& bands, std::chrono::milliseconds patience);

    dsp::AudioMailbox& mailbox_;
    const dsp::AudioSnapshot& snapshot_;
    FactorySound factory_;
};

}  // namespace dsp_ports
