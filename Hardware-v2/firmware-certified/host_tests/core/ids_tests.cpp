// uses-cert: stamp-file GOLD FAAF-8F77-A0FD-1063
/// @file
/// Host tests of the identifiers, the fixed byte values and the pin level.

#include <algorithm>
#include <cstdint>
#include <type_traits>

#include <gtest/gtest.h>

#include "core/ids.hpp"
#include "core/pin_level.hpp"
#include "ids_test_constants.hpp"

namespace {

using namespace core;
using namespace core_test;

// uses-cert: stamp GOLD BCFA-F5AE-FC60-2AB1
struct NarrowChip {
    using RegisterRep = std::uint8_t;
    using ValueRep = std::uint16_t;
};

// uses-cert: stamp GOLD DF7D-12DC-5308-2B16
struct OtherChip {
    using RegisterRep = std::uint8_t;
    using ValueRep = std::uint16_t;
};

using Address = RegisterAddress<NarrowChip>;

template <typename A, typename B>
// uses-cert: stamp GOLD 6F28-4C41-E92D-8C7B
concept Addable = requires(A a, B b) { a + b; };

template <typename A, typename B>
// uses-cert: stamp GOLD 05A2-1CAC-E202-1626
concept Subtractable = requires(A a, B b) { a - b; };

template <typename A, typename B>
// uses-cert: stamp GOLD 06EE-669F-CCC9-67D2
concept EqualComparable = requires(A a, B b) { a == b; };

static_assert(!Addable<Address, Address>);
static_assert(!Addable<Address, int>);
static_assert(!Subtractable<Crc32, Crc32>);
static_assert(!EqualComparable<Address, RegisterAddress<OtherChip>>);
static_assert(!EqualComparable<Address, RegisterValue<NarrowChip>>);
static_assert(!EqualComparable<Eui64, MacAddress>);
static_assert(!std::is_convertible_v<std::uint32_t, Crc32>);
static_assert(!std::is_constructible_v<Crc32, double>);
static_assert(!std::is_convertible_v<Crc32, std::uint32_t>);
static_assert(sizeof(Address) == sizeof(std::uint8_t));
static_assert(sizeof(RegisterValue<NarrowChip>) == sizeof(std::uint16_t));
static_assert(sizeof(MacAddress) == kMacBytes);
static_assert(std::is_trivially_copyable_v<Sha256Digest>);
static_assert(!std::is_convertible_v<decltype(kSampleMac), MacAddress>);
static_assert(Sha256Tag::kLength == kDigestBytes);
static_assert(Eui64Tag::kLength == kEuiBytes);
static_assert(MacAddressTag::kLength == kMacBytes);
static_assert(std::is_same_v<std::underlying_type_t<PinLevel>,
                             std::uint8_t>);

// uses-cert: stamp GOLD 3514-6805-F47E-C979
TEST(Id, KeepsItsRawNumberAndOrders)
{
    constexpr Address low{kLowRegister};
    constexpr Address high{kHighRegister};
    static_assert(low.value() == kLowRegister);
    EXPECT_LT(low, high);
    EXPECT_EQ(low, Address{kLowRegister});
    EXPECT_NE(low, high);
}

// uses-cert: stamp GOLD F721-3102-3CA8-9FDA
TEST(Id, TakesItsWidthFromTheChip)
{
    constexpr RegisterValue<NarrowChip> content{kWideContent};
    EXPECT_EQ(content.value(), kWideContent);
    EXPECT_EQ(Crc32{kSampleCrc}.value(), kSampleCrc);
}

// uses-cert: stamp GOLD 8584-484A-023B-FE25
TEST(FixedBytes, ComparesEveryByte)
{
    constexpr MacAddress mac{kSampleMac};
    EXPECT_EQ(mac, MacAddress{kSampleMac});
    EXPECT_NE(mac, MacAddress{kOtherMac});
}

// uses-cert: stamp GOLD 0D4E-FA3F-FE96-06E4
TEST(FixedBytes, ReadsBackItsBytes)
{
    constexpr MacAddress mac{kSampleMac};
    EXPECT_EQ(mac.bytes().size(), kMacBytes);
    EXPECT_TRUE(std::ranges::equal(mac.bytes(), kSampleMac));
}

// uses-cert: stamp GOLD D50C-0A75-CF39-5477
TEST(PinLevel, LowAndHighDiffer)
{
    EXPECT_NE(PinLevel::Low, PinLevel::High);
}

}  // namespace
