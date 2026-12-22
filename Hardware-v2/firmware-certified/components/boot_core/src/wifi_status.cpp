// uses-cert: stamp-file GOLD 8A71-FD8B-7C14-F052
/// @file
/// The locked cell of the Wi-Fi status.

#include "boot/wifi_status.hpp"

namespace boot {

// uses-cert: stamp GOLD 3480-9F16-B877-C89A
void WifiStatusCell::publishRoaming(const RoamStats& roaming) noexcept
{
    const std::lock_guard lock(mutex_);
    status_.roaming = roaming;
}

// uses-cert: stamp GOLD FFFC-8F9E-20CF-3DE6
WifiStatus WifiStatusCell::read() const noexcept
{
    const std::lock_guard lock(mutex_);
    return status_;
}

}  // namespace boot
