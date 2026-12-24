// uses-cert: stamp-file GOLD 4668-55EC-B40B-EA22
/// @file
/// The lock an installation holds while it may touch the flash.
#pragma once

#include "platform/analog_gate.hpp"
#include "recovery_shell/slot_claim.hpp"

namespace recovery_shell {

/// Holds the OTA lock of the analog gate, so that a power-on is refused,
/// and the claim of the other slot, so that an upload is refused. Released
/// on destruction. Used by the installer task only.
// uses-cert: stamp GOLD 9BA7-A2F6-C4E6-E717
class InstallLock {
public:
    /// The gate and the claim outlive the lock.
    InstallLock(platform::AnalogGate& gate, SlotClaim& claim) noexcept;

    /// Releases what is held.
    ~InstallLock();

    InstallLock(const InstallLock&) = delete;
    InstallLock& operator=(const InstallLock&) = delete;

    /// Takes both, unless it holds them or another holds one of them.
    void take() noexcept;

    /// Gives back what take() took, and nothing that another holds.
    void release() noexcept;

    /// True when an update other than this installation is running.
    [[nodiscard]] bool takenByOthers() const noexcept;

private:
    platform::AnalogGate& gate_;
    SlotClaim& claim_;
    bool held_ = false;
};

}  // namespace recovery_shell
