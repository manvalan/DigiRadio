// uses-cert: stamp-file GOLD 122A-6D2F-396E-3653
/// @file
/// Advertised name from the MAC address.

#include "ble_maint/device_name.hpp"

#include "boot/boot_constants.hpp"

namespace ble_maint {

namespace {

/// The two hexadecimal digits of a byte.
// uses-cert: stamp GOLD 1A59-7934-F5B4-A51B
std::string hexByte(std::uint8_t byte)
{
    return {boot::kSerialHexDigits[byte >> kNibbleBits],
            boot::kSerialHexDigits[byte & kNibbleMask]};
}

}  // namespace

// uses-cert: stamp GOLD F59F-CE98-7861-047F
std::string deviceName(const BoardMac& mac)
{
    return kDeviceNamePrefix + hexByte(mac[kMacBytes - 2]) +
           hexByte(mac[kMacBytes - 1]) + kDeviceNameSuffix;
}

}  // namespace ble_maint
