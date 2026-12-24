// uses-cert: stamp-file GOLD D973-5D38-5B1B-E81D
/// @file
/// Power rules of an OTA.
#include "power/ota_power_guard.hpp"

namespace power {

// uses-cert: stamp GOLD 1369-11B4-1AB3-2855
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

// uses-cert: stamp GOLD 3AE1-8943-6946-E92F
void OtaPowerGuard::succeeded() noexcept
{
    session_ = OtaSession::Idle;
}

// uses-cert: stamp GOLD 762F-3084-546B-B8DD
platform::PlatformStatus OtaPowerGuard::failed()
{
    if (session_ == OtaSession::Idle) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    session_ = OtaSession::Idle;
    parts_.gate.unlockAfterOta();
    return parts_.radio.setNormalTx();
}

// uses-cert: stamp GOLD 6C33-08E1-1146-8A5F
bool OtaPowerGuard::analogOffByOta() const noexcept
{
    return parts_.gate.analogOffByOta();
}

}  // namespace power
