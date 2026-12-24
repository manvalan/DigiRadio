// uses-cert: stamp-file GOLD 6F0A-018B-E326-8B13
/// @file
/// The port of the speaker over what the BT1058 task publishes.
#pragma once

#include "boot/speaker_listening.hpp"
#include "core/point.hpp"
#include "svc/speaker_listening_port.hpp"

namespace bt_api {

/// Reads the published state of the speaker for the services.
// uses-cert: stamp GOLD 6865-8A03-EAE9-7269
class SpeakerListeningAdapter final : public svc::ISpeakerListening {
public:
    /// Reads this, which must outlive the adapter.
    explicit SpeakerListeningAdapter(
        const boot::ISpeakerReading& published) noexcept;

    /// The state now.
    [[nodiscard]] svc::SpeakerListening state() const noexcept override;

    /// Uptime of the last change of state.
    [[nodiscard]] core::Instant<core::ms> since() const noexcept override;

private:
    const boot::ISpeakerReading& published_;
};

}  // namespace bt_api
