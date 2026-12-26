// uses-cert: stamp-file GOLD 8A7E-AAF9-2407-D9AD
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

namespace dsp_ports {

/// What the mixer reads and drives; all must outlive it.
// uses-cert: stamp GOLD 10B7-69F4-8BE2-2290
struct MixerAdapterPorts {
    /// Commands of the DSP task.
    dsp::AudioMailbox& mailbox;
    /// Status of the DSP task.
    const dsp::AudioSnapshot& snapshot;
    /// The chosen source, held still while it is used.
    svc::ISourceHold& source;
    /// The chosen volume, shown while the chip cannot be read.
    const svc::IPlaybackView& saved;
};

/// Keeps nothing of its own: every call reads the ports again. Only the mute
/// of the listened input exists, as the mute of the source; the other inputs
/// have none, and no input has one while the beep plays. It records nothing:
/// that belongs to the services.
// uses-cert: stamp GOLD 0B21-43BA-DD2F-202A
class MixerAdapter final : public api::IMixer {
public:
    /// Every port must outlive the adapter.
    // uses-cert: stamp GOLD C3C7-4570-D3DB-85B0
    explicit MixerAdapter(MixerAdapterPorts ports) noexcept
        : ports_(ports) {}

    /// Waits for a change of source under way.
    [[nodiscard]] api::MixerView view() const override;

    /// Holds the source while the commands are carried out. What may open
    /// or raise the sound while it is held is refused by the DSP task.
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
