// uses-cert: stamp-file GOLD C862-A936-EE7E-4E15
/// @file
/// What the Bluetooth speaker is doing, as the module lets it be known.
#pragma once

#include <cstdint>

#include "core/point.hpp"
#include "core/units.hpp"

namespace boot {

/// Whether a speaker is connected and listening.
enum class SpeakerListening : std::uint8_t {
    /// The module has not told the state of the link.
    Unknown,
    /// No speaker is connected.
    NoSpeaker,
    /// A speaker is connected and no audio runs.
    Linked,
    /// Audio runs and the speaker did not ask to stop it.
    Listening,
    /// Audio runs and the speaker asked to pause or stop.
    Paused,
};

/// One state and when it began.
// uses-cert: stamp GOLD 3EAE-D26B-A4E7-E2D1
struct SpeakerReading {
    /// The state.
    SpeakerListening state;
    /// Uptime of its last change; it says nothing while Unknown.
    core::Instant<core::ms> since;
};

/// Read access to the state of the speaker, safe from any task.
// uses-cert: stamp GOLD 07A0-0F82-64E7-535B
class ISpeakerReading {
public:
    virtual ~ISpeakerReading() = default;

    /// The state last published, with its instant.
    [[nodiscard]] virtual SpeakerReading reading() const noexcept = 0;
};

}  // namespace boot
