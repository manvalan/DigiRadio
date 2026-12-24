// uses-cert: stamp-file GOLD 4E11-4992-C9EA-CC9D
/// @file
/// The CRC-32 of a program image. A type of its own until core has one.
#pragma once

#include <cstdint>
#include <span>

#include "core/crc32.hpp"

namespace dsp {

/// A CRC-32 value.
// uses-cert: stamp GOLD 8AAA-72FB-D520-9E4A
class Crc32 {
public:
    /// The CRC with this value, as read from a file.
    // uses-cert: stamp GOLD 14FF-1D80-311F-CBA3
    constexpr explicit Crc32(std::uint32_t value) noexcept : value_(value) {}

    /// The CRC of these bytes.
    // uses-cert: stamp GOLD 9826-B976-3B68-025F
    [[nodiscard]] static Crc32 of(std::span<const std::uint8_t> bytes)
    {
        return Crc32{core::crc32(bytes)};
    }

    /// The value, to be written to a file.
    // uses-cert: stamp GOLD 313D-AFFC-CFEA-3D2A
    [[nodiscard]] constexpr std::uint32_t value() const noexcept
    {
        return value_;
    }

    /// Same value.
    [[nodiscard]] constexpr bool operator==(
        const Crc32&) const noexcept = default;

private:
    std::uint32_t value_;
};

}  // namespace dsp
