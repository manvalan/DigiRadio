// uses-cert: stamp-file GOLD 8B6E-6511-722B-811C
/// @file
/// Interface of the transmit power of the Wi-Fi radio.
#pragma once

#include "platform/platform_error.hpp"

namespace power {

/// The two transmit powers the firmware uses. The adapter over ESP-IDF
/// implements it in a shell component.
// uses-cert: stamp GOLD B4DE-B0CA-D2D3-120B
class IRadioPower {
public:
    /// Lets the concrete radio release its resources.
    virtual ~IRadioPower() = default;

    /// Lowers the transmit power, to spare the supply during an OTA.
    [[nodiscard]] virtual platform::PlatformStatus setReducedTx() = 0;

    /// Restores the transmit power of normal operation.
    [[nodiscard]] virtual platform::PlatformStatus setNormalTx() = 0;

protected:
    /// Only concrete radios are built; copying one would share the chip.
    IRadioPower() = default;
    IRadioPower(const IRadioPower&) = delete;
    IRadioPower& operator=(const IRadioPower&) = delete;
};

}  // namespace power
