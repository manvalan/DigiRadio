// uses-cert: stamp-file GOLD 4C05-111A-0670-8A9D
/// @file
/// Network address and port of the bridge. Types of their own until core
/// has them.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

#include "dsp/net_constants.hpp"

namespace dsp {

/// The four bytes of an IPv4 address, first byte first.
using Ipv4Octets = std::array<std::uint8_t, kIpv4OctetCount>;

/// An IPv4 address.
// uses-cert: stamp GOLD B785-36BC-D0EE-E984
class Ipv4Address {
public:
    /// The address with these bytes.
    // uses-cert: stamp GOLD E423-3594-BF62-72D7
    explicit constexpr Ipv4Address(Ipv4Octets octets) noexcept
        : octets_(octets) {}

    /// Its bytes, first byte first.
    // uses-cert: stamp GOLD 9756-EEEC-01D0-EED8
    [[nodiscard]] constexpr const Ipv4Octets& octets() const noexcept
    {
        return octets_;
    }

    /// Equality of all four bytes.
    constexpr bool operator==(const Ipv4Address&) const noexcept = default;

private:
    Ipv4Octets octets_;
};

/// The address of one host written as four decimal numbers with dots;
/// nothing for any other text, for 0.x.x.x and from 224.x.x.x up.
[[nodiscard]] std::optional<Ipv4Address> parseIpv4(std::string_view text);

/// A TCP port.
// uses-cert: stamp GOLD 230E-3D4F-B2B6-C1B7
class TcpPort {
public:
    /// The port with this number.
    // uses-cert: stamp GOLD B2C6-FAAD-883D-2FD4
    explicit constexpr TcpPort(std::uint16_t number) noexcept
        : number_(number) {}

    /// Its number.
    // uses-cert: stamp GOLD 2A7A-E1F4-DAE7-1A20
    [[nodiscard]] constexpr std::uint16_t number() const noexcept
    {
        return number_;
    }

    /// Equality of the numbers.
    constexpr bool operator==(const TcpPort&) const noexcept = default;

private:
    std::uint16_t number_;
};

}  // namespace dsp
