// uses-cert: stamp-file GOLD C095-13EF-50F5-3151
/// @file
/// The locked cell of the Wi-Fi status.

#include "boot/wifi_status.hpp"

namespace boot {

// uses-cert: stamp GOLD 9F9E-C988-36EC-2287
void WifiStatusCell::publishRoaming(const RoamStats& roaming) noexcept
{
    const std::lock_guard lock(mutex_);
    status_.roaming = roaming;
}

// uses-cert: stamp GOLD A0DD-80AC-F4AE-99C7
WifiStatus WifiStatusCell::read() const noexcept
{
    const std::lock_guard lock(mutex_);
    return status_;
}

// uses-cert: stamp GOLD 7BBE-0870-7221-FA58
void WifiStatusCell::publishOrigin(
    std::optional<CredentialOrigin> origin) noexcept
{
    const std::lock_guard lock(mutex_);
    status_.origin = origin;
}

}  // namespace boot
