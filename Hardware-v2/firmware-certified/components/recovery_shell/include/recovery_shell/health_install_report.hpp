// uses-cert: stamp-file GOLD 0D1B-E01A-A2D2-A043
/// @file
/// The observer that writes the installation into the health card.
#pragma once

#include "boot/install_status.hpp"
#include "recovery_shell/install_observer.hpp"

namespace recovery_shell {

/// Turns a snapshot into the names of the card.
// uses-cert: stamp GOLD F0BD-F1AA-CAEA-CFFA
class HealthInstallReport final : public IInstallObserver {
public:
    /// The cell outlives the report.
    // uses-cert: stamp GOLD A383-4D58-0369-F03A
    explicit HealthInstallReport(boot::InstallStatusCell& cell) noexcept
        : cell_(cell)
    {
    }

    /// Publishes the names of the snapshot.
    void onInstall(const InstallSnapshot& snapshot) override;

private:
    boot::InstallStatusCell& cell_;
};

}  // namespace recovery_shell
