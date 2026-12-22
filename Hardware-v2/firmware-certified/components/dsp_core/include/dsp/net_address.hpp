// uses-cert: stamp-file GOLD FD6C-16D0-0030-B3FA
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
// uses-cert: stamp GOLD 00E9-174B-47A6-515A
class Ipv4Address {
public:
    /// The address with these bytes.
    // uses-cert: stamp GOLD 401D-3AE4-D201-AA93
    explicit constexpr Ipv4Address(Ipv4Octets octets) noexcept
        : octets_(octets) {}

    /// Its bytes, first byte first.
    // uses-cert: stamp GOLD 6A75-B9E8-2CA4-DB79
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
// uses-cert: stamp GOLD 2986-7C79-F4E2-BBD3
class TcpPort {
public:
    /// The port with this number.
    // uses-cert: stamp GOLD 9C26-BA07-57D5-804E
    explicit constexpr TcpPort(std::uint16_t number) noexcept
        : number_(number) {}

    /// Its number.
    // uses-cert: stamp GOLD 7A82-9526-0A3A-4B1E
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
