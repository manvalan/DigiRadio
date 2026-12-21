// uses-cert: stamp-file GOLD 53C2-4C0F-9435-E3E3
/// @file
/// Limits of the maintenance password accepted over BLE.
#pragma once

#include <cstddef>

namespace ble_maint {

/// Shortest maintenance password in bytes.
constexpr std::size_t kMinPasswordBytes = 12;

/// Longest maintenance password in bytes; also the size of its buffer.
constexpr std::size_t kMaxPasswordBytes = 64;

/// First printable ASCII byte accepted in the password (space).
constexpr unsigned char kFirstPrintable = 0x20;

/// Last printable ASCII byte accepted in the password (tilde).
constexpr unsigned char kLastPrintable = 0x7E;

}  // namespace ble_maint
