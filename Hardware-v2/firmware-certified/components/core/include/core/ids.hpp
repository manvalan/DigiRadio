// uses-cert: stamp-file GOLD 2090-4EC2-3FC8-4A0F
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

/// Family of the addresses of the devices on an I2C bus.
// uses-cert: stamp GOLD B6AE-6834-309D-8186
struct I2cAddressTag {
    /// A 7 bit address, without the read/write bit.
    using Rep = std::uint8_t;
};

/// Family of the OTA application slots.
// uses-cert: stamp GOLD 0BED-C09D-28B8-B86D
struct SlotTag {
    /// Width of a slot number.
    using Rep = std::uint8_t;
};

/// Family of the TCP ports.
// uses-cert: stamp GOLD 3B53-6E0F-5446-C36E
struct TcpPortTag {
    /// Width of a port number.
    using Rep = std::uint16_t;
};

/// Family of the Wi-Fi channels.
// uses-cert: stamp GOLD 2D9F-8D68-A47A-C110
struct WifiChannelTag {
    /// Width of a channel number.
    using Rep = std::uint8_t;
};

/// Family of the UART controllers.
// uses-cert: stamp GOLD 05AF-3D50-922A-88BC
struct UartPortTag {
    /// Width of a controller number.
    using Rep = std::uint8_t;
};

/// Family of the task priorities.
// uses-cert: stamp GOLD 2723-7C4E-1B5C-E903
struct TaskPriorityTag {
    /// Width of a priority.
    using Rep = std::uint8_t;
};

/// Family of the CPU cores.
// uses-cert: stamp GOLD 1F0D-0737-CD3B-F02D
struct CpuCoreTag {
    /// Width of a core number.
    using Rep = std::uint8_t;
};

/// Family of the IPv4 addresses.
// uses-cert: stamp GOLD D791-96A5-FF3B-CEEC
struct Ipv4Tag {
    /// Bytes of an address.
    static constexpr std::size_t kLength = kIpv4AddressLength;
};

/// A SHA-256 digest.
using Sha256Digest = FixedBytes<Sha256Tag>;

/// A factory-assigned 64 bit identifier.
using Eui64 = FixedBytes<Eui64Tag>;

/// A network interface address.
using MacAddress = FixedBytes<MacAddressTag>;


/// An IPv4 address, in network order.
using Ipv4Address = FixedBytes<Ipv4Tag>;

/// A UART controller; the platform checks that the chip has it.
using UartPort = Id<UartPortTag>;

}  // namespace core
