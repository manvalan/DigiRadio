// uses-cert: stamp-file GOLD FEA6-FC59-581D-2B8D
/// @file
/// The "recovery" section of the health card: what the recovery gave.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "boot/safe_return_status.hpp"

namespace boot {

/// Tells whether a return to the safe image failed, read from the cell the
/// start writes; the cell must outlive the section.
// uses-cert: stamp GOLD B055-B74D-9CF4-A904
class RecoverySection final : public IHealthSection {
public:
    /// Reads the cell it is given.
    explicit RecoverySection(const SafeReturnStatusCell& safeReturn);

    /// The member name, "recovery".
    [[nodiscard]] SectionName name() const override;

    /// An object with the state of the return to the safe image.
    [[nodiscard]] std::optional<SectionValue> renderValue() const override;

private:
    const SafeReturnStatusCell& safeReturn_;
};

}  // namespace boot
