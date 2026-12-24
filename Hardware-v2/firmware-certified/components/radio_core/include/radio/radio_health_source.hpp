// uses-cert: stamp-file GOLD A20C-D165-C632-5983
/// @file
/// Seam through which the health of the radio is read.
#pragma once

#include "radio/radio_health.hpp"

namespace radio {

/// Gives the health of the radio. A query: it must not use the bus, so it
/// answers with what the owner of the chip last measured, and it must be
/// safe to call from another task than the owner's.
// uses-cert: stamp GOLD 2E23-6B82-23A0-130F
class IRadioHealthSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IRadioHealthSource() = default;

    /// Health at the moment of the read.
    [[nodiscard]] virtual RadioHealth health() const = 0;
};

}  // namespace radio
