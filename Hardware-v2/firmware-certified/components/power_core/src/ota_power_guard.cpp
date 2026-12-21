// uses-cert: stamp-file GOLD 1B1C-BDE9-9602-9927
/// @file
/// Power rules of an OTA.
#include "power/ota_power_guard.hpp"

namespace power {

// uses-cert: stamp GOLD FBBD-EE55-BAEB-643D
platform::PlatformStatus OtaPowerGuard::begin()
{
    if (active_) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    active_ = true;
    parts_.gate.lockForOta();
    const platform::PlatformStatus radio = parts_.radio.setReducedTx();
    const platform::PlatformStatus off = parts_.gate.shutDown();
    return radio.has_value() ? off : radio;
}

// uses-cert: stamp GOLD 022D-7426-92C8-EE55
void OtaPowerGuard::succeeded() noexcept
{
    active_ = false;
}

// uses-cert: stamp GOLD 932A-821B-387F-0C45
platform::PlatformStatus OtaPowerGuard::failed(std::uint32_t /*nowMs*/)
{
    if (!active_) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    active_ = false;
    parts_.gate.unlockAfterOta();
    return parts_.radio.setNormalTx();
}

// uses-cert: stamp GOLD E7B9-53EA-47D7-E096
bool OtaPowerGuard::analogOffByOta() const noexcept
{
    return parts_.gate.analogOffByOta();
}

}  // namespace power
