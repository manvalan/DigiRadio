// uses-cert: stamp-file GOLD 56B6-8616-3723-1557
/// @file
/// Read-only view of the analog supply, as the BT1058 service sees it.
#pragma once

#include <cstdint>

#include "bt1058/bt_power_sequencer.hpp"

namespace bt1058 {

/// Tells whether the module may be used. The service never switches the
/// supply: it only looks at it.
// uses-cert: stamp GOLD A49C-4051-CFA7-C57D
class IBtAnalogView {
public:
    /// Lets the concrete view release its resources.
    virtual ~IBtAnalogView() = default;

    /// State of the analog supply at the given time, in ms.
    [[nodiscard]] virtual AnalogState analog(std::uint32_t nowMs) const = 0;
};

}  // namespace bt1058
