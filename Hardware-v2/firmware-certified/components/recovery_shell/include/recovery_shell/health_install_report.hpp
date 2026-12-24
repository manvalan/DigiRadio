// uses-cert: stamp-file GOLD 58D4-AF08-8E5F-F3C7
/// @file
/// The observer that writes the installation into the health card.
#pragma once

#include "boot/install_status.hpp"
#include "recovery_shell/install_observer.hpp"

namespace recovery_shell {

/// Turns a snapshot into the names of the card.
// uses-cert: stamp GOLD E928-8F6C-6394-DFDA
class HealthInstallReport final : public IInstallObserver {
public:
    /// The cell outlives the report.
    // uses-cert: stamp GOLD E74E-0FC7-D015-C287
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
