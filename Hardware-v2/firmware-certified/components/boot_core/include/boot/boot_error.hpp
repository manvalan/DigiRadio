// uses-cert: stamp-file GOLD BA22-9D15-4A6A-D3FC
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
    SafeSlotBusy,
    /// The radio refused the sleep asked of the station.
    PowerSaveFailed
};

}  // namespace boot
