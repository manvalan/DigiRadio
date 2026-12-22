// uses-cert: stamp-file GOLD 30F6-07A1-70BC-791F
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

/// Digits of an address as the app reads it.
constexpr char kUpperHexDigits[] = "0123456789ABCDEF";

}  // namespace api
