// uses-cert: stamp-file GOLD CD04-1EB1-BD02-78FF
/// @file
/// The lock an installation holds while it may touch the flash.
#pragma once

#include <atomic>

#include "platform/analog_gate.hpp"
#include "recovery_shell/slot_claim.hpp"

namespace recovery_shell {

/// Holds the OTA lock of the analog gate, so that a power-on is refused,
/// and the claim of the other slot, so that an upload is refused. Released
/// on destruction. take() and release() are of the installer task; any task
/// may ask takenByOthers().
// uses-cert: stamp GOLD 7E34-3EE2-3EEC-854D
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
    std::atomic<bool> held_ = false;
};

/// Releases the lock when the scope that may have taken it ends.
// uses-cert: stamp GOLD 8207-61D3-8A63-FCBC
class ReleaseAtEnd {
public:
    /// The lock outlives the guard.
    // uses-cert: stamp GOLD 1C19-107F-C5A5-8658
    explicit ReleaseAtEnd(InstallLock& lock) noexcept : lock_(lock) {}

    /// Releases what is held.
    // uses-cert: stamp GOLD 39A6-76F7-502F-4C03
    ~ReleaseAtEnd() { lock_.release(); }

    ReleaseAtEnd(const ReleaseAtEnd&) = delete;
    ReleaseAtEnd& operator=(const ReleaseAtEnd&) = delete;

private:
    InstallLock& lock_;
};

}  // namespace recovery_shell
