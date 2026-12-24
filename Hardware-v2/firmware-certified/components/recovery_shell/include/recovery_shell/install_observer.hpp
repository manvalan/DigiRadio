// uses-cert: stamp-file GOLD 507A-4DFD-B7B0-E5C4
/// @file
/// Port that is told where the installation is.
#pragma once

#include <optional>

#include "boot/slot_info.hpp"
#include "recovery/install_record.hpp"
#include "recovery/install_refusal.hpp"

namespace recovery_shell {

/// Where the installation is at one moment.
// uses-cert: stamp GOLD EAE0-9271-6DDD-9085
struct InstallSnapshot {
    /// The stage that comes next.
    recovery::InstallStage stage = recovery::InstallStage::Idle;
    /// Why the last move stopped, if it did.
    std::optional<recovery::InstallRefusal> last;
    /// What the recovery slot holds, once it has been read.
    std::optional<boot::SlotContent> slot;
};

/// Takes a snapshot after every move.
// uses-cert: stamp GOLD C636-2119-1F1C-32DF
class IInstallObserver {
public:
    /// Lets the concrete observer release its resources.
    virtual ~IInstallObserver() = default;

    /// The installation now.
    virtual void onInstall(const InstallSnapshot& snapshot) = 0;
};

}  // namespace recovery_shell
