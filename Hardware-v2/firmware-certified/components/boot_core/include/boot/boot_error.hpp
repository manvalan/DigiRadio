// uses-cert: stamp-file GOLD ACBC-9244-2286-61F4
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
    /// The power saving of the Wi-Fi modem was not read or not set.
    ModemSavingFailed
};

}  // namespace boot
