// uses-cert: stamp-file GOLD 4C42-5627-3C2F-5F96
/// @file
/// Power rules of an OTA.
#include "power/ota_power_guard.hpp"

namespace power {

// uses-cert: stamp GOLD 7A31-CEE7-C782-BD17
platform::PlatformStatus OtaPowerGuard::begin()
{
    if (session_ == OtaSession::Running) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    session_ = OtaSession::Running;
    parts_.gate.lockForOta();
    const platform::PlatformStatus radio = parts_.radio.setReducedTx();
    const platform::PlatformStatus off = parts_.gate.shutDown();
    return radio.has_value() ? off : radio;
}

// uses-cert: stamp GOLD 8C0A-6242-649F-384E
void OtaPowerGuard::succeeded() noexcept
{
    session_ = OtaSession::Idle;
}

// uses-cert: stamp GOLD 6DDA-7158-7FE7-2713
platform::PlatformStatus OtaPowerGuard::failed()
{
    if (session_ == OtaSession::Idle) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    session_ = OtaSession::Idle;
    parts_.gate.unlockAfterOta();
    return parts_.radio.setNormalTx();
}

// uses-cert: stamp GOLD EE62-2DCF-0901-4528
bool OtaPowerGuard::analogOffByOta() const noexcept
{
    return parts_.gate.analogOffByOta();
}

}  // namespace power
