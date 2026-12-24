// uses-cert: stamp-file GOLD 09F4-88EE-B3C9-6275
/// @file
/// Where the boot takes the values of POWER_UP from.
#pragma once

#include "radio/crystal_types.hpp"

namespace radio {

/// Asked at every boot, so that a new calibration reaches the chip.
// uses-cert: stamp GOLD C7DD-78F9-EDB8-6EB3
class IPowerUpSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IPowerUpSource() = default;

    /// The values to boot with now.
    [[nodiscard]] virtual PowerUpParams powerUp() const noexcept = 0;
};

}  // namespace radio
