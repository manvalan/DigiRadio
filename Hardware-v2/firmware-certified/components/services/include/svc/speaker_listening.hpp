// uses-cert: stamp-file GOLD 5D84-EEE3-D1FB-EDC1
/// @file
/// Port to what the Bluetooth speaker says about listening: whether a
/// speaker is linked and plays the audio of the radio. Director B provides
/// it from the A2DP state of the BT1058; the idle switch-off reads it.
#pragma once

#include <cstdint>
#include <optional>

#include "core/point.hpp"

namespace svc {

/// What the speaker last said about the audio.
enum class SpeakerListening : std::uint8_t {
    /// Nothing is known yet, as after a power-on of the module.
    Unknown,
    /// No speaker is linked.
    NoSpeaker,
    /// A speaker is linked and plays no audio.
    Linked,
    /// A speaker plays the audio of the radio.
    Listening,
    /// The audio of a linked speaker is paused.
    Paused,
};

/// Read side of the speaker state; any task may ask.
// uses-cert: stamp GOLD A51B-86FC-2A12-EB3D
class ISpeakerListening {
public:
    /// Lets the concrete view release its resources.
    virtual ~ISpeakerListening() = default;

    /// The state the speaker last reported.
    [[nodiscard]] virtual SpeakerListening state() const = 0;

    /// When that state began; none while it is Unknown.
    [[nodiscard]] virtual std::optional<core::Instant<core::ms>> since()
        const = 0;

protected:
    /// Only concrete views are built; a view is not copied.
    ISpeakerListening() = default;
    ISpeakerListening(const ISpeakerListening&) = delete;
    ISpeakerListening& operator=(const ISpeakerListening&) = delete;
};

}  // namespace svc
