// uses-cert: stamp-file GOLD BAD5-88A9-CA78-414A
/// @file
/// The member of the health card about the Bluetooth module.
#pragma once

#include <optional>

#include "boot/bt_status.hpp"
#include "boot/health_section.hpp"

namespace boot {

/// Writes "bt" as an object with the state last published in the cell.
// uses-cert: stamp GOLD B9D3-7D23-36BF-DA82
class BtHealthSection final : public IHealthSection {
public:
    /// Reads the cell, which must outlive the section.
    explicit BtHealthSection(const BtStatusCell& status) noexcept;

    /// The name of the member, "bt".
    [[nodiscard]] SectionName name() const override;

    /// The object with the member "status", the name of the state, and "fw",
    /// the version of the module, once it told it.
    [[nodiscard]] std::optional<SectionValue> renderValue() const override;

private:
    const BtStatusCell& status_;
};

}  // namespace boot
