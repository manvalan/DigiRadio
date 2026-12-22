// uses-cert: stamp-file GOLD 11B7-677B-4E8E-09AB
/// @file
/// The member of the health card about the Bluetooth module.
#pragma once

#include <optional>
#include <string>

#include "boot/bt_status.hpp"
#include "boot/health_section.hpp"

namespace boot {

/// Writes "bt" as an object with the state last published in the cell.
// uses-cert: stamp GOLD 03FF-280A-C2CD-2F3D
class BtHealthSection final : public IHealthSection {
public:
    /// Reads the cell, which must outlive the section.
    explicit BtHealthSection(const BtStatusCell& status) noexcept;

    /// The name of the member, "bt".
    [[nodiscard]] SectionName name() const override;

    /// The object with the member "status", the name of the state.
    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    const BtStatusCell& status_;
};

}  // namespace boot
