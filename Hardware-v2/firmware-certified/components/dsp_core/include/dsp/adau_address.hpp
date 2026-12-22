// uses-cert: stamp-file GOLD F7FD-5D5C-E9AE-8EF1
/// @file
/// A memory or register address of the ADAU1452. A type of its own until
/// core::RegisterAddress exists.
#pragma once

#include <compare>
#include <cstdint>

#include "dsp/byte_count.hpp"
#include "dsp/dsp_constants.hpp"

namespace dsp {

/// Address of a word of memory or of a register.
// uses-cert: stamp GOLD 857F-BFF8-0F09-EC5B
class AdauAddress {
public:
    /// The address with this number.
    // uses-cert: stamp GOLD 4194-726B-8862-3F7D
    explicit constexpr AdauAddress(std::uint16_t value) noexcept
        : value_(value) {}

    /// The number sent to the chip.
    // uses-cert: stamp GOLD 706A-D9DE-6744-F4A0
    [[nodiscard]] constexpr std::uint16_t value() const noexcept
    {
        return value_;
    }

    /// Bytes this address holds: two for a register, four for memory.
    // uses-cert: stamp GOLD 6286-1606-D4EF-9571
    [[nodiscard]] constexpr ByteCount wordBytes() const noexcept
    {
        return ByteCount{value_ >= kRegisterSpaceFirst ? kRegisterBytes
                                                       : kMemoryWordBytes};
    }

    /// The address that follows this many bytes, a whole number of words.
    [[nodiscard]] constexpr AdauAddress
    // uses-cert: stamp GOLD 2443-057E-7A39-198C
    advancedPast(ByteCount bytes) const noexcept
    {
        return AdauAddress{static_cast<std::uint16_t>(
            value_ + bytes.value() / wordBytes().value())};
    }

    /// Order in the address space.
    constexpr auto operator<=>(const AdauAddress&) const noexcept = default;

private:
    std::uint16_t value_;
};

}  // namespace dsp
