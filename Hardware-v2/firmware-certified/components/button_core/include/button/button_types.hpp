// uses-cert: stamp-file GOLD 0C81-FF06-09E9-867F
/// @file
/// What the BOOT button says after the boot: its edges, the gestures read
/// from them and what a touch did.
#pragma once

#include <cstddef>
#include <cstdint>

#include "boot/button.hpp"
#include "core/point.hpp"

namespace button {

/// One change of level on the BOOT pin, as the interrupt saw it.
// uses-cert: stamp GOLD F0E9-7B7F-C293-224C
struct Edge {
    /// When it happened.
    core::Instant<core::us> at{core::Delay<core::us>{0}};
    /// The level after it.
    boot::ButtonLevel level{boot::ButtonLevel::Released};
};

/// Whether edges were lost since the reader last looked.
enum class Overflow : std::uint8_t { No, Yes };

/// What one read of the ring took.
// uses-cert: stamp GOLD 442F-4463-B73C-7B55
struct EdgeBatch {
    /// Edges written at the start of the reader's buffer.
    std::size_t count{0};
    /// Whether some edge did not fit and was dropped.
    Overflow overflow{Overflow::No};
};

/// What a finished press was.
enum class ButtonGesture : std::uint8_t {
    /// Nothing finished, or a press too short to count.
    None,
    /// A short touch: the radio goes on or off.
    Tap,
    /// Too long for a touch and too short for a long press.
    Ignored,
    /// A long press. Recognised; nothing acts on it yet.
    Long,
};

/// What the last touch did.
enum class ToggleOutcome : std::uint8_t {
    /// No touch since the boot.
    None,
    /// The radio was asked to switch off.
    TurnedOff,
    /// The radio was asked to switch on.
    TurnedOn,
    /// Dropped: an update is being received.
    RefusedOta,
    /// Refused: the board is about to reboot.
    RefusedRestart,
    /// Refused for any other reason.
    Failed,
    /// Refused: a critical battery holds the radio off.
    RefusedBattery,
    /// The radio held in standby by the app was asked to play.
    Woke,
    /// Refused: the sound is held by a cut that did not finish, so the
    /// standby stays.
    RefusedHeld,
};

/// Why the standby of the app was not left.
enum class WakeRefusal : std::uint8_t {
    /// The sound is held for another reason: the radio stays silent.
    SoundHeld,
    /// The standby could not be left for any other reason.
    Failed,
};

}  // namespace button
