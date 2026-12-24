// uses-cert: stamp-file GOLD B57D-E978-C6AD-3A78
/// @file
/// Interface of the transmit power of the Wi-Fi radio.
#pragma once

#include "platform/platform_error.hpp"

namespace power {

/// The two transmit powers the firmware uses. The adapter over ESP-IDF
/// implements it in a shell component.
// uses-cert: stamp GOLD D180-7EBC-7F07-360A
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
