// uses-cert: stamp-file GOLD F5A8-9740-C1B6-A2C9
/// @file
/// Read-only view of the analog supply, as the BT1058 service sees it.
#pragma once

#include <cstdint>

#include "bt1058/bt_power_sequencer.hpp"
#include "core/point.hpp"
#include "core/power_epoch.hpp"

namespace bt1058 {

/// Tells whether the module may be used. The service never switches the
/// supply: it only looks at it.
// uses-cert: stamp GOLD E937-111A-924E-CFA8
class IBtAnalogView {
public:
    /// Lets the concrete view release its resources.
    virtual ~IBtAnalogView() = default;

    /// State of the analog supply at the given instant.
    [[nodiscard]] virtual AnalogState analog(
        core::Instant<core::ms> now) const = 0;

    /// The power-up the supply is at: it differs after the supply was cut
    /// and raised again. To be read before analog(), so that a supply
    /// raised in between is still seen as Off.
    [[nodiscard]] virtual core::PowerEpoch powerEpoch() const = 0;
};

}  // namespace bt1058
