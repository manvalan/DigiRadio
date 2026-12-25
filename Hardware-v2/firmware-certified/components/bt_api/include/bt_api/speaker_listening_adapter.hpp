// uses-cert: stamp-file GOLD 7F25-4256-AD28-A8AD
/// @file
/// The port of the speaker over what the BT1058 task publishes.
#pragma once

#include <optional>

#include "boot/speaker_listening.hpp"
#include "core/point.hpp"
#include "svc/speaker_listening.hpp"

namespace bt_api {

/// Reads the published state of the speaker for the services. The board
/// reading has its own enum, since boot_core cannot depend on the services:
/// the adapter converts it to the one of the port.
// uses-cert: stamp GOLD 66E5-836A-39B6-448D
class SpeakerListeningAdapter final : public svc::ISpeakerListening {
public:
    /// Reads this, which must outlive the adapter.
    explicit SpeakerListeningAdapter(
        const boot::ISpeakerReading& published) noexcept;

    /// The state now.
    [[nodiscard]] svc::SpeakerListening state() const noexcept override;

    /// Uptime of the last change of state; none while it is Unknown.
    [[nodiscard]] std::optional<core::Instant<core::ms>> since()
        const noexcept override;

private:
    const boot::ISpeakerReading& published_;
};

}  // namespace bt_api
