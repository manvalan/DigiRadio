// uses-cert: stamp-file GOLD 6367-4B4C-C3AE-2F60
/// @file
/// Port that is told where the installation is.
#pragma once

#include <optional>

#include "boot/slot_info.hpp"
#include "recovery/install_record.hpp"
#include "recovery/install_refusal.hpp"

namespace recovery_shell {

/// Where the installation is at one moment.
// uses-cert: stamp GOLD 3EEC-6C0D-476D-67D0
struct InstallSnapshot {
    /// The stage that comes next.
    recovery::InstallStage stage = recovery::InstallStage::Idle;
    /// Why the last move stopped, if it did.
    std::optional<recovery::InstallRefusal> last;
    /// What the recovery slot holds, once it has been read.
    std::optional<boot::SlotContent> slot;
};

/// Takes a snapshot after every move.
// uses-cert: stamp GOLD 63F0-84AE-793F-334F
class IInstallObserver {
public:
    /// Lets the concrete observer release its resources.
    virtual ~IInstallObserver() = default;

    /// The installation now.
    virtual void onInstall(const InstallSnapshot& snapshot) = 0;
};

}  // namespace recovery_shell
