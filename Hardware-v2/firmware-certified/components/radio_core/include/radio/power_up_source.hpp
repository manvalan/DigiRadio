// uses-cert: stamp-file GOLD 517E-9371-AE26-D3E7
/// @file
/// Where the boot takes the values of POWER_UP from.
#pragma once

#include "radio/crystal_types.hpp"

namespace radio {

/// Asked at every boot, so that a new calibration reaches the chip.
// uses-cert: stamp GOLD 378A-CBAB-5AEA-5453
class IPowerUpSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IPowerUpSource() = default;

    /// The values to boot with now.
    [[nodiscard]] virtual PowerUpParams powerUp() const noexcept = 0;
};

}  // namespace radio
