// uses-cert: stamp-file GOLD CDB2-327A-44D3-FF00
/// @file
/// Names of the mDNS announcement, as the legacy firmware and the app have
/// them.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace net_shell {

/// Bytes of a hardware address (EUI-48).
constexpr std::size_t kMacBytes = 6;

/// A hardware address.
using MacAddress = std::array<std::uint8_t, kMacBytes>;

/// First byte of the address that goes into the hostname.
constexpr std::size_t kSuffixFirstByte = 3;

/// Start of the hostname; the app looks for "igiradio" in the service name.
constexpr char kHostnamePrefix[] = "igiradio-";

/// Digits of the suffix. Upper case, as the legacy firmware writes it; mDNS
/// names ignore case, so the app's lower-case "igiradio-xxxxxx.local"
/// resolves to it.
constexpr char kSuffixDigits[] = "0123456789ABCDEF";

/// Values of one hexadecimal digit.
constexpr unsigned kDigitBase = 16;

/// Service the app browses for.
constexpr char kServiceType[] = "_http";

/// Protocol of the service.
constexpr char kServiceProto[] = "_tcp";

}  // namespace net_shell
