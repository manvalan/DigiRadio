// uses-cert: stamp-file GOLD 9172-A30F-1635-233F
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
// uses-cert: stamp GOLD D900-080A-299A-2BEE
class AdauAddress {
public:
    /// The address with this number.
    // uses-cert: stamp GOLD 0D95-58FD-8A39-1AE9
    explicit constexpr AdauAddress(std::uint16_t value) noexcept
        : value_(value) {}

    /// The number sent to the chip.
    // uses-cert: stamp GOLD B084-AA17-84A9-46A3
    [[nodiscard]] constexpr std::uint16_t value() const noexcept
    {
        return value_;
    }

    /// Bytes this address holds: two for a register, four for memory.
    // uses-cert: stamp GOLD 4383-7D78-1A3F-616D
    [[nodiscard]] constexpr ByteCount wordBytes() const noexcept
    {
        return ByteCount{value_ >= kRegisterSpaceFirst ? kRegisterBytes
                                                       : kMemoryWordBytes};
    }

    /// The address that follows this many bytes, a whole number of words.
    [[nodiscard]] constexpr AdauAddress
    // uses-cert: stamp GOLD 9891-24A0-A719-416D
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
