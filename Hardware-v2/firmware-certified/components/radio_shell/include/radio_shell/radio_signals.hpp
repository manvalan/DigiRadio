// uses-cert: stamp-file GOLD 11DC-1416-AAAA-8CC5
/// @file
/// Seam over the RTOS signals that the command mailbox waits on.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace radio_shell {

/// One slot of the mailbox.
enum class ReplySlot : std::uint8_t {};

/// Binary signals: a raise that no one waits for is kept for the next wait.
/// A wait returns on the signal or when the time is over, and says neither:
/// the caller looks at its state again.
// uses-cert: stamp GOLD 5B3D-8807-0C30-A98B
class IRadioSignals {
public:
    /// Lets the concrete signals release their resources.
    virtual ~IRadioSignals() = default;

    /// Says that a command waits.
    virtual void raiseWork() = 0;

    /// Waits for a command at most that long.
    virtual void waitWork(core::Delay<core::ms> most) = 0;

    /// Says that the reply of a slot is ready.
    virtual void raiseReply(ReplySlot slot) = 0;

    /// Waits for the reply of a slot at most that long.
    virtual void waitReply(ReplySlot slot, core::Delay<core::ms> most) = 0;
};

}  // namespace radio_shell
