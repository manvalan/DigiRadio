// uses-cert: stamp-file GOLD 1267-CCF3-79DF-865C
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
    TaskStartFailed
};

}  // namespace boot
