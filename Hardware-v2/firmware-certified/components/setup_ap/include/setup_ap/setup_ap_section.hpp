// uses-cert: stamp-file GOLD 6147-07CA-8B3D-F6C2
/// @file
/// The member of the health card about the access point.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "setup_ap/ap_state_cell.hpp"

namespace setup_ap {

/// Writes "setup_ap" as an object with the state and the fault last
/// published in the cell.
// uses-cert: stamp GOLD 666E-6ECD-7C09-E539
class SetupApSection final : public boot::IHealthSection {
public:
    /// Reads the cell, which must outlive the section.
    explicit SetupApSection(const ApStateCell& state) noexcept;

    /// The name of the member, "setup_ap".
    [[nodiscard]] boot::SectionName name() const override;

    /// The object with the members "state" and "fault".
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const ApStateCell& state_;
};

}  // namespace setup_ap
