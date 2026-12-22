// uses-cert: stamp-file GOLD F281-52EB-817D-2B54
/// @file
/// Sizes of network addresses. Values only: no function lives here.
#pragma once

#include <cstddef>
#include <cstdint>

namespace dsp {

/// Bytes of an IPv4 address.
constexpr std::size_t kIpv4OctetCount = 4;

/// First byte from which an address is no longer one host: multicast,
/// reserved and broadcast.
constexpr std::uint8_t kIpv4FirstMulticast = 224;

}  // namespace dsp
