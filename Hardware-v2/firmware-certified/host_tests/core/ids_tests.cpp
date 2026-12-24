// uses-cert: stamp-file GOLD AE3B-EC0A-6B66-6D1F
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

// uses-cert: stamp GOLD D136-5F60-FD7C-9AC9
struct NarrowChip {
    using RegisterRep = std::uint8_t;
    using ValueRep = std::uint16_t;
};

// uses-cert: stamp GOLD 1DFF-F322-0539-81F7
struct OtherChip {
    using RegisterRep = std::uint8_t;
    using ValueRep = std::uint16_t;
};

using Address = RegisterAddress<NarrowChip>;

template <typename A, typename B>
// uses-cert: stamp GOLD 6183-B53E-32E7-7E86
concept Addable = requires(A a, B b) { a + b; };

template <typename A, typename B>
// uses-cert: stamp GOLD F8EB-96BB-53D2-E8A3
concept Subtractable = requires(A a, B b) { a - b; };

template <typename A, typename B>
// uses-cert: stamp GOLD 72C4-A66C-2987-CBA7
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

// uses-cert: stamp GOLD D0B3-26D2-281F-8FBD
TEST(Id, KeepsItsRawNumberAndOrders)
{
    constexpr Address low{kLowRegister};
    constexpr Address high{kHighRegister};
    static_assert(low.value() == kLowRegister);
    EXPECT_LT(low, high);
    EXPECT_EQ(low, Address{kLowRegister});
    EXPECT_NE(low, high);
}

// uses-cert: stamp GOLD 2BB3-5FA6-F9E1-3F57
TEST(Id, TakesItsWidthFromTheChip)
{
    constexpr RegisterValue<NarrowChip> content{kWideContent};
    EXPECT_EQ(content.value(), kWideContent);
    EXPECT_EQ(Crc32{kSampleCrc}.value(), kSampleCrc);
}

// uses-cert: stamp GOLD 90FF-74B0-D48D-AAFB
TEST(FixedBytes, ComparesEveryByte)
{
    constexpr MacAddress mac{kSampleMac};
    EXPECT_EQ(mac, MacAddress{kSampleMac});
    EXPECT_NE(mac, MacAddress{kOtherMac});
}

// uses-cert: stamp GOLD 5BAE-4F75-142A-3FDA
TEST(FixedBytes, ReadsBackItsBytes)
{
    constexpr MacAddress mac{kSampleMac};
    EXPECT_EQ(mac.bytes().size(), kMacBytes);
    EXPECT_TRUE(std::ranges::equal(mac.bytes(), kSampleMac));
}

// uses-cert: stamp GOLD 5001-C702-0301-D1AC
TEST(PinLevel, LowAndHighDiffer)
{
    EXPECT_NE(PinLevel::Low, PinLevel::High);
}

}  // namespace
