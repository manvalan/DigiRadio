// uses-cert: stamp-file GOLD 99EF-3F73-4981-1BDC
/// @file
/// Port: whether the Bluetooth speaker is listening.
#pragma once

#include "boot/speaker_listening.hpp"
#include "core/point.hpp"

namespace svc {

/// Whether a speaker is connected and listening.
using SpeakerListening = boot::SpeakerListening;

/// Read only, safe from any task. Unknown means that the module did not tell:
/// it is not a proof that nobody listens. Linked and Paused mean a speaker
/// that is connected and hears nothing it asked for. state() and since()
/// are two reads: a change between them gives the new instant.
// uses-cert: stamp GOLD 02BB-CE94-05B6-0DB5
class ISpeakerListening {
public:
    virtual ~ISpeakerListening() = default;

    /// The state now.
    [[nodiscard]] virtual SpeakerListening state() const noexcept = 0;

    /// Uptime of the last change of state; it says nothing while Unknown.
    [[nodiscard]] virtual core::Instant<core::ms> since() const noexcept = 0;
};

}  // namespace svc
