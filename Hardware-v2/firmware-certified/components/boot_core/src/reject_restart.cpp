// uses-cert: stamp-file GOLD 2EAE-32B8-C53E-741C
/// @file
/// The order of the one restart after a failed rejection.

#include "boot/reject_restart.hpp"

namespace boot {

// uses-cert: stamp GOLD DD8F-F12B-931F-F17B
RejectRestart::RejectRestart(RejectRestartParts parts) noexcept
    : parts_(parts)
{
}

/// The note is read before anything is touched, and written before the
/// restart is asked: a power cut in between leaves no second restart, and the
/// bootloader discards the trial image at that boot all the same.
// uses-cert: stamp GOLD 5F34-3735-93AF-97AA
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
