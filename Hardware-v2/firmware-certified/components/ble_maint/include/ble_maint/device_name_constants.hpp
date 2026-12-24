// uses-cert: stamp-file GOLD 94D4-A9E8-26A1-9CEB
/// @file
/// Parts of the name a board advertises under.
#pragma once

#include <cstddef>

namespace ble_maint {

/// Bytes of a MAC address.
constexpr std::size_t kMacBytes = 6;

/// Start of the advertised name.
constexpr char kDeviceNamePrefix[] = "DigiRadio-";

/// End of the advertised name; the app looks for it.
constexpr char kDeviceNameSuffix[] = "-MAINT";

/// Bits of one hexadecimal digit.
constexpr unsigned kNibbleBits = 4;

/// Mask of one hexadecimal digit.
constexpr unsigned kNibbleMask = 0x0F;

}  // namespace ble_maint
