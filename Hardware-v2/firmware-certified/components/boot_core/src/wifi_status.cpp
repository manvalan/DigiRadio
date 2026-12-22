// uses-cert: stamp-file GOLD 29EE-2AE2-A390-59A0
/// @file
/// The locked cell of the Wi-Fi status.

#include "boot/wifi_status.hpp"

namespace boot {

// uses-cert: stamp GOLD A812-9963-0B73-6990
void WifiStatusCell::publishRoaming(const RoamStats& roaming) noexcept
{
    const std::lock_guard lock(mutex_);
    status_.roaming = roaming;
}

// uses-cert: stamp GOLD 8765-F0A6-3F89-3EDF
WifiStatus WifiStatusCell::read() const noexcept
{
    const std::lock_guard lock(mutex_);
    return status_;
}

// uses-cert: stamp GOLD 6889-0574-DF24-A072
void WifiStatusCell::publishOrigin(CredentialOrigin origin) noexcept
{
    const std::lock_guard lock(mutex_);
    status_.origin = origin;
}

}  // namespace boot
