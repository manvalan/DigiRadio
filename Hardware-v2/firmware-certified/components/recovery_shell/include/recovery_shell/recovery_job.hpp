// uses-cert: stamp-file GOLD DAAD-E29D-D636-DAB3
/// @file
/// The installation of the recovery image, as a job of the long worker.
#pragma once

#include <expected>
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
// uses-cert: stamp GOLD B044-5A46-147E-7D4C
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
/// with a pause between two moves. The lock is held during every move that
/// may change the flash, and without a gap from the last check of the
/// conditions until the installer rests, whatever the outcome.
/// An entry that ended Done or Failed is left alone until the file changes;
/// one that is Retrying is visited again.
// uses-cert: stamp GOLD 06B9-5ADF-0842-7D19
class RecoveryJob final : public net_shell::IBackgroundJob {
public:
    /// Works with the parts.
    // uses-cert: stamp GOLD E58D-61FD-1067-7377
    explicit RecoveryJob(const RecoveryJobParts& parts) noexcept
        : parts_(parts)
    {
    }

    /// One visit. It blocks on the network and on the flash.
    void run() override;

private:
    void adopt(recovery::RecoveryEntry offer);
    using Move =
        std::expected<recovery::InstallStage, recovery::InstallRefusal>;

    [[nodiscard]] bool settled() const;
    void drive();
    void move();
    void tell();
    void note(const Move& made);
    void survey();
    void publish();

    RecoveryJobParts parts_;
    std::optional<recovery::RecoveryEntry> entry_;
    std::optional<recovery::RecoveryInstaller> installer_;
    std::optional<recovery::InstallRefusal> last_;
    std::optional<boot::SlotContent> slot_;
};

}  // namespace recovery_shell
