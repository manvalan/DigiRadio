// uses-cert: stamp-file GOLD 19A9-8A07-4987-A064
/// @file
/// The member of the health card about the Bluetooth module.
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "boot/bt_status.hpp"
#include "boot/health_section.hpp"

namespace boot {

/// Writes "bt" as an object with the state last published in the cell.
// uses-cert: stamp GOLD ADD8-24CF-71F4-5037
class BtHealthSection final : public IHealthSection {
public:
    /// Reads the cell, which must outlive the section.
    explicit BtHealthSection(const BtStatusCell& status) noexcept;

    /// The name of the member, "bt".
    [[nodiscard]] std::string_view name() const override;

    /// The object with the member "status", the name of the state.
    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    const BtStatusCell& status_;
};

}  // namespace boot
