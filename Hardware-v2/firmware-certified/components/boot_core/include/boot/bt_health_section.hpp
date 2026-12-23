// uses-cert: stamp-file GOLD 2928-8152-4C12-B7BD
/// @file
/// The member of the health card about the Bluetooth module.
#pragma once

#include <optional>

#include "boot/bt_status.hpp"
#include "boot/health_section.hpp"

namespace boot {

/// Writes "bt" as an object with the state last published in the cell.
// uses-cert: stamp GOLD D9C4-3DA3-846D-66C0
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
    /// "streaming_before_dsp", and "discarded_lines", the lines of the
    /// format dropped as not valid since the module was powered.
    [[nodiscard]] std::optional<SectionValue> renderValue() const override;

private:
    const BtStatusCell& status_;
};

}  // namespace boot
