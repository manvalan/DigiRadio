// uses-cert: stamp-file GOLD DC2A-471C-8F02-DF6D
/// @file
/// The number of a pin that exists on the chip.
#pragma once

#include <algorithm>
#include <compare>
#include <cstdint>
#include <expected>

#include "core/bounded.hpp"
#include "core/hardware_constants.hpp"

namespace core {

/// A GPIO of the ESP32-S31: it always names a pin of the chip.
// uses-cert: stamp GOLD 5D92-D706-02B2-468A
class GpioNumber {
public:
    /// The checked pin, or why the number names none.
    // uses-cert: stamp GOLD 14D4-38C7-ABF7-BDBF
    [[nodiscard]] static constexpr std::expected<GpioNumber, RangeError> make(
        std::uint8_t number) noexcept
    {
        if (number > kMaxGpioNumber) {
            return std::unexpected(RangeError::AboveMax);
        }
        if (std::ranges::find(kAbsentGpioNumbers, number) !=
            kAbsentGpioNumbers.end()) {
            return std::unexpected(RangeError::Gap);
        }
        return GpioNumber(number);
    }

    /// A constant: a number without a pin is a compile error.
    // uses-cert: stamp GOLD 8540-6B2F-9A63-F529
    [[nodiscard]] static consteval GpioNumber fixed(std::uint8_t number)
    {
        if (!make(number)) {
            detail::fixedValueIsOutOfRange();
        }
        return GpioNumber(number);
    }

    /// The number, for the drivers.
    // uses-cert: stamp GOLD 5489-BD71-6A80-2630
    [[nodiscard]] constexpr std::uint8_t value() const noexcept
    {
        return number_;
    }

    /// Same pin.
    [[nodiscard]] constexpr bool operator==(
        const GpioNumber &) const noexcept = default;

    /// Order of the numbers.
    [[nodiscard]] constexpr auto operator<=>(
        const GpioNumber &) const noexcept = default;

private:
    // uses-cert: stamp GOLD AF69-85D5-75F7-9291
    constexpr explicit GpioNumber(std::uint8_t number) noexcept
        : number_(number)
    {
    }

    std::uint8_t number_;
};

}  // namespace core
