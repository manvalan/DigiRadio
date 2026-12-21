// uses-cert: stamp-file GOLD 60ED-9372-8491-7C1B
/// @file
/// The "recovery" section of the health card: what the recovery gave.
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "boot/health_section.hpp"
#include "boot/safe_return_status.hpp"

namespace boot {

/// Tells whether a return to the safe image failed, read from the cell the
/// start writes; the cell must outlive the section.
// uses-cert: stamp GOLD B1D9-6261-5649-1F78
class RecoverySection final : public IHealthSection {
public:
    /// Reads the cell it is given.
    explicit RecoverySection(const SafeReturnStatusCell& safeReturn);

    /// The member name, "recovery".
    [[nodiscard]] std::string_view name() const override;

    /// An object with the state of the return to the safe image.
    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    const SafeReturnStatusCell& safeReturn_;
};

}  // namespace boot
