// uses-cert: stamp-file GOLD CF52-A3EE-D183-B216
/// @file
/// The member of the health card about the Bluetooth module.
#pragma once

#include <optional>

#include "boot/bt_status.hpp"
#include "boot/health_section.hpp"

namespace boot {

/// Writes "bt" as an object with the state last published in the cell.
// uses-cert: stamp GOLD 28E0-C755-E8F8-DCC0
class BtHealthSection final : public IHealthSection {
public:
    /// Reads the cell, which must outlive the section.
    explicit BtHealthSection(const BtStatusCell& status) noexcept;

    /// The name of the member, "bt".
    [[nodiscard]] SectionName name() const override;

    /// The object with the member "status", the name of the state.
    [[nodiscard]] std::optional<SectionValue> renderValue() const override;

private:
    const BtStatusCell& status_;
};

}  // namespace boot
