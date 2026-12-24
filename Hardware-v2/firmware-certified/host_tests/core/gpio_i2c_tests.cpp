// uses-cert: stamp-file GOLD 5A50-5EF1-251E-0CFC
/// @file
/// Host tests of the pin numbers and of the I2C addresses.

#include <cstdint>
#include <type_traits>

#include <gtest/gtest.h>

#include "core/gpio_number.hpp"
#include "core/unit_ranges.hpp"
#include "gpio_i2c_test_constants.hpp"

namespace {

using namespace core;
using namespace core_test;

using RawAddress = Id<I2cAddressTag>;

template <std::uint8_t N>
concept PinCompiles = requires {
    typename std::integral_constant<bool, (GpioNumber::fixed(N), true)>;
};

template <std::uint8_t N>
concept AddressCompiles = requires {
    typename std::integral_constant<
        bool, (I2cAddress::fixed(RawAddress{N}), true)>;
};

template <typename T>
// uses-cert: stamp GOLD 31E7-79F7-153F-35A7
concept Addable = requires(T a, T b) { a + b; };

static_assert(PinCompiles<kPresentPins.front()>);
static_assert(PinCompiles<kPresentPins.back()>);
static_assert(!PinCompiles<kFirstAbsentPin>);
static_assert(!PinCompiles<kSecondAbsentPin>);
static_assert(!PinCompiles<kTooHighPin>);
static_assert(AddressCompiles<kLowestAddress>);
static_assert(AddressCompiles<kHighestAddress>);
static_assert(!AddressCompiles<kTooLowAddress>);
static_assert(!AddressCompiles<kTooHighAddress>);
static_assert(!std::is_constructible_v<GpioNumber, std::uint8_t>);
static_assert(!std::is_convertible_v<std::uint8_t, GpioNumber>);
static_assert(!std::is_default_constructible_v<GpioNumber>);
static_assert(!std::is_constructible_v<I2cAddress, RawAddress>);
static_assert(!std::is_convertible_v<std::uint8_t, I2cAddress>);
static_assert(!Addable<GpioNumber>);
static_assert(!Addable<I2cAddress>);
static_assert(sizeof(GpioNumber) == sizeof(std::uint8_t));
static_assert(sizeof(I2cAddress) == sizeof(std::uint8_t));

// uses-cert: stamp GOLD 23BB-9449-DD4B-79FF
TEST(GpioNumber, AcceptsTheEndsOfEveryRunOfPins)
{
    for (const std::uint8_t number : kPresentPins) {
        const auto pin = GpioNumber::make(number);
        ASSERT_TRUE(pin.has_value());
        EXPECT_EQ(pin->value(), number);
    }
}

// uses-cert: stamp GOLD 3CF0-5FAA-1ABC-FD83
TEST(GpioNumber, RefusesTheNumbersWithoutAPin)
{
    EXPECT_EQ(GpioNumber::make(kFirstAbsentPin).error(), RangeError::Gap);
    EXPECT_EQ(GpioNumber::make(kSecondAbsentPin).error(), RangeError::Gap);
    EXPECT_EQ(GpioNumber::make(kTooHighPin).error(), RangeError::AboveMax);
}

// uses-cert: stamp GOLD 4946-9D61-AFD6-F0A1
TEST(GpioNumber, BuildsConstantsAndComparesThem)
{
    constexpr auto low = GpioNumber::fixed(kPresentPins.front());
    constexpr auto high = GpioNumber::fixed(kPresentPins.back());
    static_assert(low.value() == kPresentPins.front());
    EXPECT_LT(low, high);
    EXPECT_EQ(low, GpioNumber::make(kPresentPins.front()).value());
    EXPECT_NE(low, high);
}

// uses-cert: stamp GOLD CBD0-6986-C111-D57F
TEST(I2cAddress, AcceptsBothEndsOfTheRange)
{
    const auto lowest = I2cAddress::make(RawAddress{kLowestAddress});
    const auto highest = I2cAddress::make(RawAddress{kHighestAddress});
    ASSERT_TRUE(lowest.has_value());
    ASSERT_TRUE(highest.has_value());
    EXPECT_EQ(lowest->value().value(), kLowestAddress);
    EXPECT_EQ(highest->value().value(), kHighestAddress);
}

// uses-cert: stamp GOLD DE1B-8B67-9F06-FBA8
TEST(I2cAddress, RefusesTheReservedAddresses)
{
    EXPECT_EQ(I2cAddress::make(RawAddress{kTooLowAddress}).error(),
              RangeError::BelowMin);
    EXPECT_EQ(I2cAddress::make(RawAddress{kTooHighAddress}).error(),
              RangeError::AboveMax);
}

}  // namespace
