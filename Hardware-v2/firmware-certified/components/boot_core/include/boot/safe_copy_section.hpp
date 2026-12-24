// uses-cert: stamp-file GOLD 487F-B026-E723-F9F4
/// @file
/// The member of the health card about the copy of the network.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "boot/mirror_status_cell.hpp"

namespace boot {

/// Writes "safe_copy": whether the safe image holds the network in use, and
/// why. It never writes the name or the password.
// uses-cert: stamp GOLD 623A-6979-609A-1C0D
class SafeCopySection final : public IHealthSection {
public:
    /// Reads the cell, which must outlive the section.
    explicit SafeCopySection(const MirrorStatusCell& status) noexcept;

    /// The name of the member, "safe_copy".
    [[nodiscard]] SectionName name() const override;

    /// The object with "copied", true when the safe image holds the network,
    /// and "reason", the name of the state.
    [[nodiscard]] std::optional<SectionValue> renderValue() const override;

private:
    const MirrorStatusCell& status_;
};

}  // namespace boot
