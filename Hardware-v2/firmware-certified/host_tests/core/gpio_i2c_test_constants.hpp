// uses-cert: stamp-file GOLD BAE8-AAD4-992B-E985
/// @file
/// Values used only by the tests of the pin numbers and I2C addresses.
#pragma once

#include <array>
#include <cstdint>

namespace core_test {

/// The ends of the three runs of pins of the chip.
constexpr std::array<std::uint8_t, 6> kPresentPins{0, 28, 30, 40, 42, 61};

/// The first number without a pin.
constexpr std::uint8_t kFirstAbsentPin = 29;

/// The second number without a pin.
constexpr std::uint8_t kSecondAbsentPin = 41;

/// One over the highest pin.
constexpr std::uint8_t kTooHighPin = 62;

/// One under the lowest I2C address.
constexpr std::uint8_t kTooLowAddress = 0x07;

/// The lowest I2C address.
constexpr std::uint8_t kLowestAddress = 0x08;

/// The highest I2C address.
constexpr std::uint8_t kHighestAddress = 0x77;

/// One over the highest I2C address.
constexpr std::uint8_t kTooHighAddress = 0x78;

}  // namespace core_test
