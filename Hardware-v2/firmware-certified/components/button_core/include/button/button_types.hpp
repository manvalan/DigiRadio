// uses-cert: stamp-file GOLD 3D88-B2D5-4E1F-6C22
/// @file
/// What the BOOT button says after the boot: its edges, the gestures read
/// from them and what a touch did.
#pragma once

#include <cstdint>

#include "boot/button.hpp"
#include "core/point.hpp"

namespace button {

/// One change of level on the BOOT pin, as the interrupt saw it.
// uses-cert: stamp GOLD BA7F-7FA0-C990-B619
struct Edge {
    /// When it happened.
    core::Instant<core::us> at;
    /// The level after it.
    boot::ButtonLevel level;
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
};

}  // namespace button
