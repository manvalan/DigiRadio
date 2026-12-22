// uses-cert: stamp-file GOLD 59B1-5776-E894-1E57
/// @file
/// Limits and formats of the Bluetooth routes.
#pragma once

#include <cstddef>
#include <cstdint>

namespace api {

/// Longest name of another device, in bytes of UTF-8 (Bluetooth limit).
constexpr std::size_t kMaxPeerNameBytes = 248;

/// Most reconnection attempts the module takes (AT+AUTOCONN).
constexpr std::uint8_t kMaxReconnectAttempts = 15;

/// Highest mask of the codecs the module takes (AT+APTXCFG, six bits).
constexpr std::uint8_t kMaxCodecMask = 63;

/// Shortest scan of the module, in seconds.
constexpr std::uint8_t kMinBtScanSeconds = 1;

/// Longest scan of the module, in seconds.
constexpr std::uint8_t kMaxBtScanSeconds = 255;

/// Seconds of a scan that states none, or one out of range.
constexpr std::uint8_t kDefaultBtScanSeconds = 45;

/// Digits of an address as the app reads it.
constexpr char kUpperHexDigits[] = "0123456789ABCDEF";

}  // namespace api
