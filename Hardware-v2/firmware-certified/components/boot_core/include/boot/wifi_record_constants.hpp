// uses-cert: stamp-file GOLD D306-3BE5-FA28-9AF5
/// @file
/// Layout of the stored Wi-Fi credentials record.
#pragma once

#include <cstddef>
#include <cstdint>

#include "boot/wifi_constants.hpp"

namespace boot {

/// Version byte at the start of the record.
constexpr std::uint8_t kWifiRecordVersion = 1;

/// Offset of the length of the network name.
constexpr std::size_t kWifiRecordSsidLengthAt = 1;

/// Offset of the length of the passphrase.
constexpr std::size_t kWifiRecordPassLengthAt = 2;

/// Bytes before the network name: version, name length, passphrase length.
constexpr std::size_t kWifiRecordHeaderBytes = 3;

/// Largest well-formed record: the header, the longest name and a hex key.
constexpr std::size_t kWifiRecordMaxBytes =
    kWifiRecordHeaderBytes + kWifiSsidMaxBytes + kWifiPskHexDigits;

}  // namespace boot
