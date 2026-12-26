// uses-cert: stamp-file GOLD BB66-5132-E9BE-4614
/// @file
/// Reasons why a command of the boot path fails.
#pragma once

namespace boot {

/// Reasons why a command against the board fails. Each value names the step
/// that failed, so the caller can report it without guessing.
enum class BootError {
    InvalidSlot,
    ActivationFailed,
    ConfirmFailed,
    RejectFailed,
    ConnectFailed,
    BodyReadFailed,
    SlotReadFailed,
    ListenFailed,
    TaskStartFailed,
    ScanFailed,
    /// The radio is taken by another scan: nothing was looked at.
    ScanBusy,
    RoamFailed,
    NetworkStackFailed,
    /// The installer is rewriting the safe slot: it cannot be chosen now.
    SafeSlotBusy
};

}  // namespace boot
