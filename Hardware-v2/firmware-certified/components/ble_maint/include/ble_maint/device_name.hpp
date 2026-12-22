// uses-cert: stamp-file GOLD 8E4C-2838-F361-B490
/// @file
/// The name a board advertises under, told apart by its MAC address.
#pragma once

#include <array>
#include <cstdint>
#include <string>

#include "ble_maint/device_name_constants.hpp"

namespace ble_maint {

/// A MAC address of the chip, first byte first.
using BoardMac = std::array<std::uint8_t, kMacBytes>;

/// "DigiRadio-XXXX-MAINT", XXXX being the last two bytes of the address in
/// upper case hexadecimal.
[[nodiscard]] std::string deviceName(const BoardMac& mac);

}  // namespace ble_maint
