// uses-cert: stamp-file GOLD 6FCC-9928-9C5E-39DA
/// @file
/// Name under which ble_maint uses the CRC-32 of the core component.
#pragma once

#include "core/crc32.hpp"

namespace ble_maint {

/// CRC-32 that protects the stored records; see core::crc32.
using core::crc32;

}  // namespace ble_maint
