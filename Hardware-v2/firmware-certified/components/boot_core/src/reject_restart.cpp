// uses-cert: stamp-file GOLD 02C3-3D3B-F942-F2E2
/// @file
/// The order of the one restart after a failed rejection.

#include "boot/reject_restart.hpp"

namespace boot {

// uses-cert: stamp GOLD C80B-1B1D-78B8-F1D3
RejectRestart::RejectRestart(RejectRestartParts parts) noexcept
    : parts_(parts)
{
}

/// The note is read before anything is touched, and written before the
/// restart is asked: a power cut in between leaves no second restart, and the
/// bootloader discards the trial image at that boot all the same.
// uses-cert: stamp GOLD B3B6-A8BE-DAE9-9EE1
void RejectRestart::restartOnce(IBootControl& control)
{
    if (parts_.image.runningState() != BootImageState::PendingVerify) {
        return;
    }
    const auto made = parts_.note.read();
    if (!made || *made == RejectRestartMade::Yes) {
        return;
    }
    parts_.quiet.mute();
    parts_.quiet.analogOff();
    if (parts_.note.record()) {
        control.restart();
    }
}

}  // namespace boot
