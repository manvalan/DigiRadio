// uses-cert: stamp-file GOLD 03E6-975F-5214-C107
/// @file
/// The "recovery" section of the health card: what the recovery gave.
#pragma once

#include <optional>

#include "boot/brownout_tally.hpp"
#include "boot/health_section.hpp"
#include "boot/install_status.hpp"
#include "boot/safe_return_status.hpp"

namespace boot {

/// Tells whether a return to the safe image failed and how many boots
/// followed a brownout, read from what the start writes; both must outlive
/// the section.
// uses-cert: stamp GOLD 9813-99A6-1D43-CC1D
class RecoverySection final : public IHealthSection {
public:
    /// Reads the cell and the count it is given.
    RecoverySection(const SafeReturnStatusCell& safeReturn,
                    const BrownoutTally& brownouts);

    /// Also tells the installation of the recovery image; the cell must
    /// outlive the section.
    RecoverySection(const SafeReturnStatusCell& safeReturn,
                    const BrownoutTally& brownouts,
                    const InstallStatusCell& install);

    /// The member name, "recovery".
    [[nodiscard]] SectionName name() const override;

    /// An object with the state of the return to the safe image and the
    /// count of brownouts, null when it is not known.
    [[nodiscard]] std::optional<SectionValue> renderValue() const override;

private:
    const SafeReturnStatusCell& safeReturn_;
    const BrownoutTally& brownouts_;
    const InstallStatusCell* install_ = nullptr;
};

}  // namespace boot
