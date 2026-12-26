// uses-cert: stamp-file GOLD BDAF-121C-E8F1-43BB
/// @file
/// What "listening" is made of and what the radio reports about it.
#pragma once

#include <cstdint>
#include <optional>

#include "core/point.hpp"
#include "power/analog_status.hpp"

namespace power {

/// What the speaker last said about the audio. It mirrors
/// svc::SpeakerListening: power does not depend on the services.
enum class SpeakerState : std::uint8_t {
    /// Nothing is known yet.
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

/// Whether the output is open or held shut by standby.
enum class OutputMode : std::uint8_t { Open, Standby };

/// What feeds the radio.
enum class SupplyKind : std::uint8_t { Usb, Battery };

/// Whether the radio switches off by itself on battery with nobody
/// listening.
enum class IdleOffRule : std::uint8_t { Disabled, Enabled };

/// Whether the radio comes back by itself after a restart.
enum class ResumeRule : std::uint8_t { Resume, StayOff };

/// Where the listening stands.
enum class ListeningState : std::uint8_t {
    /// The analog domain is off.
    Off,
    /// Powered, not yet settled.
    Starting,
    /// Someone is listening.
    Listening,
    /// On with nobody listening.
    Idle,
    /// Muted, about to be switched off.
    Stopping,
};

/// Why the analog domain was last switched off since the boot.
enum class OffCause : std::uint8_t {
    None,
    Person,
    Idle,
    BatteryCritical,
    Ota,
    Restart,
    /// The sleep timer of a listener ran out.
    Sleep,
    /// A board without a gauge ran on battery for kUnmanagedOnBattery.
    BatteryUnmanaged,
};

/// Whether the idle rule asks for the switch-off.
enum class IdleVerdict : std::uint8_t { Keep, SwitchOff };

/// What is read of the radio at one moment.
// uses-cert: stamp GOLD 2F12-CC5C-6FE8-5958
struct ListeningReadings {
    /// Power of the analog domain.
    AnalogState analog;
    /// What the speaker said.
    SpeakerState speaker;
    /// Open output or standby.
    OutputMode output;
    /// USB or battery.
    SupplyKind supply;
};

/// What the health card reads about the listening.
// uses-cert: stamp GOLD E18C-E00D-B71C-D4AA
struct ListeningView {
    /// Where the listening stands.
    ListeningState state;
    /// Time left before the idle switch-off; none when none is counting.
    std::optional<core::Delay<core::ms>> idleOffIn;
    /// Why the radio was last switched off.
    OffCause lastOff;
};

/// Read side of the listening; any task may ask.
// uses-cert: stamp GOLD 9D43-AC12-BA6F-BE3D
class IListeningView {
public:
    /// Lets the concrete view release its resources.
    virtual ~IListeningView() = default;

    /// The listening as of now.
    [[nodiscard]] virtual ListeningView view(
        core::Instant<core::ms> now) const = 0;

protected:
    /// Only concrete views are built; a view is not copied.
    IListeningView() = default;
    IListeningView(const IListeningView&) = delete;
    IListeningView& operator=(const IListeningView&) = delete;
};

}  // namespace power
