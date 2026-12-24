// uses-cert: stamp-file GOLD 11F7-114F-3F2C-39BD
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
// uses-cert: stamp GOLD 353A-EAF5-2FF1-E90F
struct SpeakerReading {
    /// The state.
    SpeakerListening state;
    /// Uptime of its last change; it says nothing while Unknown.
    core::Instant<core::ms> since;
};

/// Read access to the state of the speaker, safe from any task.
// uses-cert: stamp GOLD E8B2-F90A-1DE5-D678
class ISpeakerReading {
public:
    virtual ~ISpeakerReading() = default;

    /// The state last published, with its instant.
    [[nodiscard]] virtual SpeakerReading reading() const noexcept = 0;
};

}  // namespace boot
