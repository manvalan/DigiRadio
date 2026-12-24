// uses-cert: stamp-file GOLD 50B7-F54F-4FA4-BE2E
/// @file
/// The installation of the recovery image, as a job of the long worker.
#pragma once

#include <optional>

#include "api/site_recovery.hpp"
#include "boot/delay.hpp"
#include "net_shell/background_job.hpp"
#include "recovery/installer_ports.hpp"
#include "recovery/recovery_installer.hpp"
#include "recovery_shell/install_lock.hpp"
#include "recovery_shell/install_observer.hpp"

namespace recovery_shell {

/// What the job works with; all of it outlives the job.
// uses-cert: stamp GOLD 76B4-5F3C-D813-1D69
struct RecoveryJobParts {
    /// What the site offers.
    const api::IRecoveryOffer& offer;
    /// The ports of the installer.
    recovery::InstallerPorts ports;
    /// Held while the flash may be touched.
    InstallLock& lock;
    /// Rest between two blocks.
    boot::IDelay& delay;
    /// Told after every move.
    IInstallObserver& observer;
};

/// One run reads what is offered and ticks the installer until it rests,
/// with a pause between two moves. The lock is held from before the last
/// check of the conditions until the installer rests, whatever the outcome.
/// An entry that ended Done or Failed is left alone until the file changes.
// uses-cert: stamp GOLD 7C87-FADD-5CA4-A3EC
class RecoveryJob final : public net_shell::IBackgroundJob {
public:
    /// Works with the parts.
    // uses-cert: stamp GOLD 1E1B-8EA6-CAFE-998B
    explicit RecoveryJob(const RecoveryJobParts& parts) noexcept
        : parts_(parts)
    {
    }

    /// One visit. It blocks on the network and on the flash.
    void run() override;

private:
    void adopt(recovery::RecoveryEntry offer);
    [[nodiscard]] bool settled() const;
    void drive();
    void move();
    void survey();
    void publish();

    RecoveryJobParts parts_;
    std::optional<recovery::RecoveryEntry> entry_;
    std::optional<recovery::RecoveryInstaller> installer_;
    std::optional<recovery::InstallRefusal> last_;
    std::optional<boot::SlotContent> slot_;
};

}  // namespace recovery_shell
