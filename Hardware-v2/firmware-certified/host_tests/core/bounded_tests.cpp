// uses-cert: stamp-file GOLD 210C-25EC-0957-AEC9
/// @file
/// Host tests of the bounded values.

#include <cstdint>
#include <type_traits>

#include <gtest/gtest.h>

#include "bounded_test_constants.hpp"
#include "core/unit_ranges.hpp"

namespace {

using namespace core;
using namespace core_test;

using Percent = Bounded<Quantity<percent>, PercentRange>;

template <std::int32_t V, typename Target = BaudRate>
concept FixedCompiles = requires {
    typename std::integral_constant<
        bool, (Target::fixed(Quantity<baud>{V}), true)>;
};

static_assert(FixedCompiles<kSlowestBaud>);
static_assert(FixedCompiles<kFastestBaud>);
static_assert(!FixedCompiles<kTooSlowBaud>);
static_assert(!FixedCompiles<kTooFastBaud>);
static_assert(!std::is_constructible_v<BaudRate, Quantity<baud>>);
static_assert(!std::is_default_constructible_v<BaudRate>);
static_assert(sizeof(BaudRate) == sizeof(std::int32_t));
static_assert(std::is_trivially_copyable_v<BaudRate>);

// uses-cert: stamp GOLD 2353-64D6-C447-25B8
TEST(Bounded, AcceptsBothEndsOfTheRange)
{
    const auto slowest = BaudRate::make(Quantity<baud>{kSlowestBaud});
    const auto fastest = BaudRate::make(Quantity<baud>{kFastestBaud});
    ASSERT_TRUE(slowest.has_value());
    ASSERT_TRUE(fastest.has_value());
    EXPECT_EQ(slowest->value().value(), kSlowestBaud);
    EXPECT_EQ(fastest->value().value(), kFastestBaud);
}

// uses-cert: stamp GOLD 0419-F15F-C7F4-23A9
TEST(Bounded, RefusesAValueJustOutside)
{
    const auto slow = BaudRate::make(Quantity<baud>{kTooSlowBaud});
    const auto fast = BaudRate::make(Quantity<baud>{kTooFastBaud});
    ASSERT_FALSE(slow.has_value());
    ASSERT_FALSE(fast.has_value());
    EXPECT_EQ(slow.error(), RangeError::BelowMin);
    EXPECT_EQ(fast.error(), RangeError::AboveMax);
}

// uses-cert: stamp GOLD 4061-A68B-9F84-4266
TEST(Bounded, ChecksPercentagesTheSameWay)
{
    EXPECT_TRUE(Percent::make(Quantity<percent>{kNonePercent}));
    EXPECT_TRUE(Percent::make(Quantity<percent>{kFullPercent}));
    EXPECT_EQ(Percent::make(Quantity<percent>{kUnderPercent}).error(),
              RangeError::BelowMin);
    EXPECT_EQ(Percent::make(Quantity<percent>{kOverPercent}).error(),
              RangeError::AboveMax);
}

// uses-cert: stamp GOLD A302-DDFB-1A47-73E6
TEST(Bounded, BuildsConstantsAndComparesThem)
{
    constexpr auto usual = BaudRate::fixed(Quantity<baud>{kUsualBaud});
    constexpr auto slowest = BaudRate::fixed(Quantity<baud>{kSlowestBaud});
    static_assert(usual.value().value() == kUsualBaud);
    EXPECT_LT(slowest, usual);
    EXPECT_EQ(usual, BaudRate::make(usual.value()).value());
    EXPECT_NE(usual, slowest);
}

}  // namespace
