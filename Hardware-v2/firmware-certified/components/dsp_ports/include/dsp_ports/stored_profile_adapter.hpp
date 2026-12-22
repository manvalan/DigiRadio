// uses-cert: stamp-file GOLD 20DF-1390-CA09-7096
/// @file
/// The saved audio profile, applied again over the DSP task.
#pragma once

#include <expected>

#include "api/port_failure.hpp"
#include "api/stored_audio_profile.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp_ports/routed_source.hpp"
#include "svc/audio_source.hpp"
#include "svc/profile_book.hpp"
#include "svc/sound_profile_sink.hpp"
#include "svc/source_hold.hpp"
#include "svc/source_ports.hpp"

namespace dsp_ports {

/// What the adapter reads and drives; all must outlive it.
// uses-cert: stamp GOLD 6AF8-B802-9C47-F234
struct StoredProfilePorts {
    /// Keeps the source still while it is written again.
    svc::ISourceHold& source;
    /// Connects a source to the output.
    svc::ISourceRoute& route;
    /// Says which input the chip has.
    const IRoutedSource& routed;
    /// The saved sound of each source.
    const svc::ProfileBook& book;
    /// Writes a sound to the DSP.
    svc::ISoundProfileSink& sink;
    /// Status of the DSP task.
    const dsp::AudioSnapshot& snapshot;
};

/// Brings back the saved sound of the source in use after something else may
/// have changed it, such as a new download of the program. It never sets the
/// volume: that is for whoever owns svc::IVolume. It reaches the chip only
/// through the commands of the DSP task, and stores nothing.
// uses-cert: stamp GOLD D7C4-9BC0-F42B-8F82
class StoredProfileAdapter final : public api::IStoredAudioProfile {
public:
    /// Every port must outlive the adapter.
    // uses-cert: stamp GOLD 0F05-5CC1-857B-C0B1
    explicit StoredProfileAdapter(StoredProfilePorts ports) noexcept
        : ports_(ports) {}

    /// Routes the source in use again if the chip has another input, with no
    /// mute around it, then writes its saved sound. AnalogOff or NotBooted,
    /// with nothing sent, without the supply or a running DSP. A refused route
    /// is Unavailable, timed out or not, and no sound is then written. It
    /// waits for a change of source under way, then for two commands at most.
    [[nodiscard]] std::expected<void, api::PortFailure> reapply() override;

private:
    [[nodiscard]] std::expected<void, api::PortFailure> ready() const;
    [[nodiscard]] std::expected<void, api::PortFailure> restoreRoute(
        svc::AudioSource source);
    [[nodiscard]] std::expected<void, api::PortFailure> restoreSound(
        svc::AudioSource source);

    StoredProfilePorts ports_;
};

}  // namespace dsp_ports
