// uses-cert: stamp-file GOLD AC31-2481-D82F-E6F9
/// @file
/// Any property of the Si4684 as the trial image reads and writes it.
#pragma once

#include <cstdint>
#include <expected>

#include "radio/property.hpp"

namespace radio {

/// Why the trial image refuses a write.
enum class TrialError : std::uint8_t {
    /// The property is one the firmware owns: read only.
    Protected,
    /// The band already keeps as many writes as it can.
    Full,
};

/// What a property command answered: the 16 bits read or written, or why
/// the trial refused the write.
using ChipAnswer = std::expected<std::uint16_t, TrialError>;

/// The address of a property. Any address can be read; the protected ones
/// cannot be written.
// uses-cert: stamp GOLD 2CFC-EAA2-2784-ED01
class PropertyAddress {
public:
    /// An address to read: every one is allowed.
    [[nodiscard]] static PropertyAddress readable(std::uint16_t raw) noexcept;

    /// An address to write; Protected for the ones the firmware owns.
    [[nodiscard]] static std::expected<PropertyAddress, TrialError> writable(
        std::uint16_t raw) noexcept;

    /// The address as the chip reads it.
    [[nodiscard]] std::uint16_t raw() const noexcept;

    /// Same address.
    [[nodiscard]] bool operator==(const PropertyAddress&) const = default;

private:
    explicit PropertyAddress(std::uint16_t raw) noexcept;

    std::uint16_t raw_;
};

/// The 16 bits of a property.
// uses-cert: stamp GOLD 14DE-2AE4-4440-1444
class PropertyWord {
public:
    /// Any value: the chip checks its own ranges.
    explicit PropertyWord(std::uint16_t raw) noexcept;

    /// The value as the chip reads it.
    [[nodiscard]] std::uint16_t raw() const noexcept;

    /// Same value.
    [[nodiscard]] bool operator==(const PropertyWord&) const = default;

private:
    std::uint16_t raw_;
};

/// The only way from an address and a word to a Property.
// uses-cert: stamp GOLD 0EC3-D02B-A00A-D01D
class RawProperties {
public:
    /// The property to send with SET_PROPERTY.
    [[nodiscard]] static Property of(PropertyAddress address,
                                     PropertyWord word) noexcept;
};

}  // namespace radio
