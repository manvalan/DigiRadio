// uses-cert: stamp-file GOLD 79E7-1E95-FF4D-5013
/// @file
/// The "recovery" section of the health card: what the recovery gave.
#pragma once

#include <optional>

#include "boot/brownout_tally.hpp"
#include "boot/health_section.hpp"
#include "boot/install_status.hpp"
#include "core/restart_pending.hpp"
#include "boot/safe_return_status.hpp"
#include "boot/safe_switch.hpp"

namespace boot {

/// The note of the last switch and the installation of the recovery image.
// uses-cert: stamp GOLD 8C4B-6B90-283E-CE02
struct SwitchAndInstall {
    /// Why production last switched to the safe image.
    const ISafeSwitchNote& lastSwitch;
    /// Where the installation is.
    const InstallStatusCell& install;
};

/// Tells whether a return to the safe image failed, how many boots followed
/// a brownout, whether a restart is pending and why production last switched
/// to the safe image, read from what the start writes; all must outlive the
/// section.
// uses-cert: stamp GOLD 5E7D-758F-12F8-CA25
class RecoverySection final : public IHealthSection {
public:
    /// Reads the cell, the count, the restart view and the note it is given.
    RecoverySection(const SafeReturnStatusCell& safeReturn,
                    const BrownoutTally& brownouts,
                    const core::IRestartPending& restart,
                    const ISafeSwitchNote& lastSwitch);

    /// Also tells the installation of the recovery image; the cell must
    /// outlive the section.
    RecoverySection(const SafeReturnStatusCell& safeReturn,
                    const BrownoutTally& brownouts,
                    const core::IRestartPending& restart,
                    SwitchAndInstall records);

    /// The member name, "recovery".
    [[nodiscard]] SectionName name() const override;

    /// An object with the state of the return to the safe image, the count
    /// of brownouts, null when it is not known, restart_pending, last_switch:
    /// the name of the reason, "none" when nothing was noted and "unknown"
    /// when the note cannot be read; and, when the installation is told, its
    /// stage, last stop and slot.
    [[nodiscard]] std::optional<SectionValue> renderValue() const override;

private:
    const SafeReturnStatusCell& safeReturn_;
    const BrownoutTally& brownouts_;
    const core::IRestartPending& restart_;
    const ISafeSwitchNote& lastSwitch_;
    const InstallStatusCell* install_ = nullptr;
};

}  // namespace boot
