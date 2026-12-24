// uses-cert: stamp-file GOLD 0E71-6956-FAA2-46D4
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
// uses-cert: stamp GOLD BA8E-95E7-3C5F-2D3B
template <typename Chip>
struct RegisterTag {
    /// Width of an address, set by the chip.
    using Rep = typename Chip::RegisterRep;
};

/// Family of the register contents of one chip.
// uses-cert: stamp GOLD 7F02-4871-D594-D351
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
// uses-cert: stamp GOLD 22A2-CF62-782E-EF87
struct Crc32Tag {
    /// Width of the CRC.
    using Rep = std::uint32_t;
};

/// A CRC-32.
using Crc32 = Id<Crc32Tag>;

/// Family of the SHA-256 digests.
// uses-cert: stamp GOLD 778A-77F8-55B4-DB28
struct Sha256Tag {
    /// Bytes of a digest.
    static constexpr std::size_t kLength = kSha256DigestLength;
};

/// Family of the EUI-64 identifiers.
// uses-cert: stamp GOLD 90B5-B502-E22D-EEFC
struct Eui64Tag {
    /// Bytes of an identifier.
    static constexpr std::size_t kLength = kEui64Length;
};

/// Family of the MAC addresses.
// uses-cert: stamp GOLD 1B11-4600-1055-B8DC
struct MacAddressTag {
    /// Bytes of an address.
    static constexpr std::size_t kLength = kMacAddressLength;
};

/// Family of the addresses of the devices on an I2C bus.
// uses-cert: stamp GOLD 8029-DA8D-2A4A-61E3
struct I2cAddressTag {
    /// A 7 bit address, without the read/write bit.
    using Rep = std::uint8_t;
};

/// Family of the OTA application slots.
// uses-cert: stamp GOLD 31CE-B68D-F08F-D59C
struct SlotTag {
    /// Width of a slot number.
    using Rep = std::uint8_t;
};

/// Family of the TCP ports.
// uses-cert: stamp GOLD C5D5-9546-FB45-58CB
struct TcpPortTag {
    /// Width of a port number.
    using Rep = std::uint16_t;
};

/// Family of the Wi-Fi channels.
// uses-cert: stamp GOLD B7F5-AC44-ACDF-FECF
struct WifiChannelTag {
    /// Width of a channel number.
    using Rep = std::uint8_t;
};

/// Family of the UART controllers.
// uses-cert: stamp GOLD E370-2291-DCEE-85C2
struct UartPortTag {
    /// Width of a controller number.
    using Rep = std::uint8_t;
};

/// Family of the task priorities.
// uses-cert: stamp GOLD 5443-32DC-FD0D-ED20
struct TaskPriorityTag {
    /// Width of a priority.
    using Rep = std::uint8_t;
};

/// Family of the CPU cores.
// uses-cert: stamp GOLD 6B4B-2627-2490-B34F
struct CpuCoreTag {
    /// Width of a core number.
    using Rep = std::uint8_t;
};

/// Family of the IPv4 addresses.
// uses-cert: stamp GOLD 8F9A-C449-04B6-DE3B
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
