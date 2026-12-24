// uses-cert: stamp-file GOLD 5096-7902-2E8E-2063
/// @file
/// The locked cell of the Wi-Fi status.

#include "boot/wifi_status.hpp"

namespace boot {

// uses-cert: stamp GOLD 506C-2744-622D-EC64
void WifiStatusCell::publishRoaming(const RoamStats& roaming) noexcept
{
    const std::lock_guard lock(mutex_);
    status_.roaming = roaming;
}

// uses-cert: stamp GOLD 4FCF-CA46-CEA0-1566
WifiStatus WifiStatusCell::read() const noexcept
{
    const std::lock_guard lock(mutex_);
    return status_;
}

}  // namespace boot
