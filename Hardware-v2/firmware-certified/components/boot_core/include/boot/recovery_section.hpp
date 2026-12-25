// uses-cert: stamp-file GOLD FAC7-3879-7B53-B87C
/// @file
/// The "recovery" section of the health card: what the recovery gave.
#pragma once

#include <optional>

#include "boot/brownout_tally.hpp"
#include "boot/health_section.hpp"
#include "boot/install_status.hpp"
#include "core/restart_pending.hpp"
#include "boot/safe_return_status.hpp"

namespace boot {

/// Tells whether a return to the safe image failed, how many boots followed
/// a brownout and whether a restart is pending, read from what the start
/// writes; all must outlive the section.
// uses-cert: stamp GOLD 2007-DD96-6FB3-2F59
class RecoverySection final : public IHealthSection {
public:
    /// Reads the cell, the count and the restart view it is given.
    RecoverySection(const SafeReturnStatusCell& safeReturn,
                    const BrownoutTally& brownouts,
                    const core::IRestartPending& restart);

    /// Also tells the installation of the recovery image; the cell must
    /// outlive the section.
    RecoverySection(const SafeReturnStatusCell& safeReturn,
                    const BrownoutTally& brownouts,
                    const core::IRestartPending& restart,
                    const InstallStatusCell& install);

    /// The member name, "recovery".
    [[nodiscard]] SectionName name() const override;

    /// An object with the state of the return to the safe image, the count
    /// of brownouts, null when it is not known, restart_pending and, when
    /// the installation is told, its stage, last stop and slot.
    [[nodiscard]] std::optional<SectionValue> renderValue() const override;

private:
    const SafeReturnStatusCell& safeReturn_;
    const BrownoutTally& brownouts_;
    const core::IRestartPending& restart_;
    const InstallStatusCell* install_ = nullptr;
};

}  // namespace boot
