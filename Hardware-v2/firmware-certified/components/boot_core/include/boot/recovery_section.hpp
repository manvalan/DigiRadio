// uses-cert: stamp-file GOLD 3CA9-CE0D-E12D-D7E7
/// @file
/// The "recovery" section of the health card: what the recovery gave.
#pragma once

#include <optional>

#include "boot/brownout_tally.hpp"
#include "boot/health_section.hpp"
#include "core/restart_pending.hpp"
#include "boot/safe_return_status.hpp"

namespace boot {

/// Tells whether a return to the safe image failed, how many boots followed
/// a brownout and whether a restart is pending; all must outlive the
/// section.
// uses-cert: stamp GOLD 6BDD-8339-38CF-E1A7
class RecoverySection final : public IHealthSection {
public:
    /// Reads the cell, the count and the restart view it is given.
    RecoverySection(const SafeReturnStatusCell& safeReturn,
                    const BrownoutTally& brownouts,
                    const core::IRestartPending& restart);

    /// The member name, "recovery".
    [[nodiscard]] SectionName name() const override;

    /// An object with the state of the return to the safe image, the count
    /// of brownouts, null when it is not known, and restart_pending.
    [[nodiscard]] std::optional<SectionValue> renderValue() const override;

private:
    const SafeReturnStatusCell& safeReturn_;
    const BrownoutTally& brownouts_;
    const core::IRestartPending& restart_;
};

}  // namespace boot
