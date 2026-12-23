// uses-cert: stamp-file GOLD 7D23-C402-A1FA-F0E4
/// @file
/// The member of the health card about the Bluetooth module.
#pragma once

#include <optional>

#include "boot/bt_status.hpp"
#include "boot/health_section.hpp"

namespace boot {

/// Writes "bt" as an object with the state last published in the cell.
// uses-cert: stamp GOLD BCC8-424C-D10C-C727
class BtHealthSection final : public IHealthSection {
public:
    /// Reads the cell, which must outlive the section.
    explicit BtHealthSection(const BtStatusCell& status) noexcept;

    /// The name of the member, "bt".
    [[nodiscard]] SectionName name() const override;

    /// The object with the member "status", the name of the state, and "fw",
    /// the version of the module, once it told it, and "profile_before", the
    /// PROFILE to put back, once one was replaced. Then "i2s_rate_hz",
    /// "a2dp_rate_hz" and "codec", null while not known, and
    /// "streaming_before_dsp".
    [[nodiscard]] std::optional<SectionValue> renderValue() const override;

private:
    const BtStatusCell& status_;
};

}  // namespace boot
