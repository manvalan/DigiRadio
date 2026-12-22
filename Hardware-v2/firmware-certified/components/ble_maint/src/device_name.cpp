// uses-cert: stamp-file GOLD E248-4169-62A1-A1DE
/// @file
/// Advertised name from the MAC address.

#include "ble_maint/device_name.hpp"

#include "boot/boot_constants.hpp"

namespace ble_maint {

namespace {

/// The two hexadecimal digits of a byte.
// uses-cert: stamp GOLD B151-A90D-8552-CB1A
std::string hexByte(std::uint8_t byte)
{
    return {boot::kSerialHexDigits[byte >> kNibbleBits],
            boot::kSerialHexDigits[byte & kNibbleMask]};
}

}  // namespace

// uses-cert: stamp GOLD DE1A-A803-A343-E6AE
std::string deviceName(const BoardMac& mac)
{
    return kDeviceNamePrefix + hexByte(mac[kMacBytes - 2]) +
           hexByte(mac[kMacBytes - 1]) + kDeviceNameSuffix;
}

}  // namespace ble_maint
