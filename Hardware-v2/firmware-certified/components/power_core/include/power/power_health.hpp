// uses-cert: stamp-file GOLD 00FB-6490-B440-25E0
/// @file
/// The "power" member of the health card.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "power/power_snapshot.hpp"

namespace power {

/// Writes the latest snapshot: battery_fitted, charge, hold_reason, faults
/// (the present byte of REG0C), source, soc in percent, cell_mv and gauge.
/// What was
/// not read is null, and so is the whole member before the first snapshot.
/// It owns the cell the services task publishes into.
// uses-cert: stamp GOLD CA9D-BF39-FF53-D617
class PowerHealth final : public boot::IHealthSection {
public:
    /// The name of the member.
    [[nodiscard]] boot::SectionName name() const override;

    /// The object of the latest snapshot.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

    /// Where the services task publishes and the other tasks read.
    [[nodiscard]] PowerSnapshotCell& cell() noexcept;

private:
    PowerSnapshotCell cell_;
};

}  // namespace power
