// uses-cert: stamp-file GOLD 0093-81E9-544F-0CC2
/// @file
/// The mixer of the HTTP layer over the DSP task.
#pragma once

#include <expected>
#include <span>

#include "api/mixer.hpp"
#include "dsp/audio_mailbox.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp/mixer_rules.hpp"
#include "svc/audio_source.hpp"
#include "svc/playback_view.hpp"
#include "svc/source_hold.hpp"
#include "svc/standby_view.hpp"

namespace dsp_ports {

/// What the mixer reads and drives; all must outlive it.
// uses-cert: stamp GOLD B231-C858-0B80-1A4D
struct MixerAdapterPorts {
    /// Commands of the DSP task.
    dsp::AudioMailbox& mailbox;
    /// Status of the DSP task.
    const dsp::AudioSnapshot& snapshot;
    /// The chosen source, held still while it is used.
    svc::ISourceHold& source;
    /// The chosen volume, shown while the chip cannot be read.
    const svc::IPlaybackView& saved;
    /// Whether the output is held shut by a standby.
    const svc::IStandbyView& standby;
};

/// Keeps nothing of its own: every call reads the ports again. Only the mute
/// of the listened input exists, as the mute of the source; the other inputs
/// have none, and no input has one while the beep plays. It records nothing:
/// that belongs to the services.
// uses-cert: stamp GOLD C8B4-7A57-8D8C-3C3B
class MixerAdapter final : public api::IMixer {
public:
    /// Every port must outlive the adapter.
    // uses-cert: stamp GOLD C3C7-4570-D3DB-85B0
    explicit MixerAdapter(MixerAdapterPorts ports) noexcept
        : ports_(ports) {}

    /// Waits for a change of source under way.
    [[nodiscard]] api::MixerView view() const override;

    /// Holds the source while the commands are carried out. Busy, with
    /// nothing sent, while a standby holds the output shut.
    [[nodiscard]] std::expected<void, dsp::MixerRefusal> apply(
        std::span<const dsp::MixerChange> changes) override;

private:
    [[nodiscard]] api::MixerView seen(const svc::SourceHold& held) const;
    [[nodiscard]] std::expected<void, dsp::MixerRefusal> ready() const;
    std::expected<void, dsp::MixerRefusal> send(
        const dsp::MixerAction& action);

    MixerAdapterPorts ports_;
};

}  // namespace dsp_ports
