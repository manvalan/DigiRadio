// uses-cert: stamp-file GOLD 22E3-EFB3-ED11-FD9D
/// @file
/// Seam through which the health of the radio is read.
#pragma once

#include "radio/radio_health.hpp"

namespace radio {

/// Gives the health of the radio. A query: it must not use the bus, so it
/// answers with what the owner of the chip last measured, and it must be
/// safe to call from another task than the owner's.
// uses-cert: stamp GOLD 49F6-B76E-9894-09C7
class IRadioHealthSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IRadioHealthSource() = default;

    /// Health at the moment of the read.
    [[nodiscard]] virtual RadioHealth health() const = 0;
};

}  // namespace radio
