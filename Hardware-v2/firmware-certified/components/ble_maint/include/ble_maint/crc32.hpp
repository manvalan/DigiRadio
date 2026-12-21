// uses-cert: stamp-file GOLD 4438-C186-9CDC-E03B
/// @file
/// Name under which ble_maint uses the CRC-32 of the core component.
#pragma once

#include "core/crc32.hpp"

namespace ble_maint {

/// CRC-32 that protects the stored records; see core::crc32.
using core::crc32;

}  // namespace ble_maint
