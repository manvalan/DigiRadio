// uses-cert: stamp-file GOLD 993D-4741-0A10-D03A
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

// uses-cert: stamp GOLD 68AA-20E3-37F4-1737
TEST(Bounded, AcceptsBothEndsOfTheRange)
{
    const auto slowest = BaudRate::make(Quantity<baud>{kSlowestBaud});
    const auto fastest = BaudRate::make(Quantity<baud>{kFastestBaud});
    ASSERT_TRUE(slowest.has_value());
    ASSERT_TRUE(fastest.has_value());
    EXPECT_EQ(slowest->value().value(), kSlowestBaud);
    EXPECT_EQ(fastest->value().value(), kFastestBaud);
}

// uses-cert: stamp GOLD 1B6C-A355-2014-6A50
TEST(Bounded, RefusesAValueJustOutside)
{
    const auto slow = BaudRate::make(Quantity<baud>{kTooSlowBaud});
    const auto fast = BaudRate::make(Quantity<baud>{kTooFastBaud});
    ASSERT_FALSE(slow.has_value());
    ASSERT_FALSE(fast.has_value());
    EXPECT_EQ(slow.error(), RangeError::BelowMin);
    EXPECT_EQ(fast.error(), RangeError::AboveMax);
}

// uses-cert: stamp GOLD 2678-E660-9536-9289
TEST(Bounded, ChecksPercentagesTheSameWay)
{
    EXPECT_TRUE(Percent::make(Quantity<percent>{kNonePercent}));
    EXPECT_TRUE(Percent::make(Quantity<percent>{kFullPercent}));
    EXPECT_EQ(Percent::make(Quantity<percent>{kUnderPercent}).error(),
              RangeError::BelowMin);
    EXPECT_EQ(Percent::make(Quantity<percent>{kOverPercent}).error(),
              RangeError::AboveMax);
}

// uses-cert: stamp GOLD 101E-7DB6-1903-7FD2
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
