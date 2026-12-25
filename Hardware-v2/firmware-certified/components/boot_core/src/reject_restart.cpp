// uses-cert: stamp-file GOLD D510-96BE-1E1D-2E26
/// @file
/// The order of the one restart after a failed rejection.

#include "boot/reject_restart.hpp"

namespace boot {

// uses-cert: stamp GOLD 0331-0D03-2F0C-FBB2
RejectRestart::RejectRestart(RejectRestartParts parts) noexcept
    : parts_(parts)
{
}

// uses-cert: stamp GOLD 2A5A-55FD-4DB6-B455
void RejectRestart::silence()
{
    parts_.quiet.mute();
    parts_.quiet.analogOff();
}

/// The note is read before anything is touched, and written before the
/// restart is asked: a power cut in between leaves no second restart, and the
/// bootloader discards the trial image at that boot all the same.
// uses-cert: stamp GOLD 15A8-E394-6188-4781
void RejectRestart::restartOnce(IBootControl& control)
{
    if (parts_.image.runningState() != BootImageState::PendingVerify) {
        return;
    }
    const auto made = parts_.note.read();
    if (!made || *made == RejectRestartMade::Yes) {
        return;
    }
    silence();
    if (parts_.note.record()) {
        control.restart();
    }
}

}  // namespace boot
