// uses-cert: stamp-file GOLD 0AC9-F32E-DE04-083E
/// @file
/// Identifiers shared by the components.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/fixed_bytes.hpp"
#include "core/id.hpp"
#include "core/id_constants.hpp"

namespace core {

/// Family of the register addresses of one chip.
// uses-cert: stamp GOLD BCC9-4F71-DBC5-31C1
template <typename Chip>
struct RegisterTag {
    /// Width of an address, set by the chip.
    using Rep = typename Chip::RegisterRep;
};

/// Family of the register contents of one chip.
// uses-cert: stamp GOLD 8B13-6646-C693-FBFB
template <typename Chip>
struct RegisterValueTag {
    /// Width of a register, set by the chip.
    using Rep = typename Chip::ValueRep;
};

/// Address of a register of this chip.
template <typename Chip>
using RegisterAddress = Id<RegisterTag<Chip>>;

/// Content of a register of this chip.
template <typename Chip>
using RegisterValue = Id<RegisterValueTag<Chip>>;

/// Family of the CRC-32 values.
// uses-cert: stamp GOLD C777-8710-31DA-0A42
struct Crc32Tag {
    /// Width of the CRC.
    using Rep = std::uint32_t;
};

/// A CRC-32.
using Crc32 = Id<Crc32Tag>;

/// Family of the SHA-256 digests.
// uses-cert: stamp GOLD 5F02-C2E5-6B7D-A7FC
struct Sha256Tag {
    /// Bytes of a digest.
    static constexpr std::size_t kLength = kSha256DigestLength;
};

/// Family of the EUI-64 identifiers.
// uses-cert: stamp GOLD D3C8-1A5F-0E43-D1D8
struct Eui64Tag {
    /// Bytes of an identifier.
    static constexpr std::size_t kLength = kEui64Length;
};

/// Family of the MAC addresses.
// uses-cert: stamp GOLD 529F-FC68-95A4-D90F
struct MacAddressTag {
    /// Bytes of an address.
    static constexpr std::size_t kLength = kMacAddressLength;
};

/// A SHA-256 digest.
using Sha256Digest = FixedBytes<Sha256Tag>;

/// A factory-assigned 64 bit identifier.
using Eui64 = FixedBytes<Eui64Tag>;

/// A network interface address.
using MacAddress = FixedBytes<MacAddressTag>;

}  // namespace core
