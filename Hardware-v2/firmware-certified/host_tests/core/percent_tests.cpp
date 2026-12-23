// uses-cert: stamp-file GOLD 5599-42B6-00B5-0975
/// @file
/// Host tests of the percentage shared by the components.

#include <type_traits>

#include <gtest/gtest.h>

#include "core/percent.hpp"
#include "percent_test_constants.hpp"

namespace {

using namespace core;
using namespace core_test;

static_assert(!std::is_constructible_v<Percent, std::uint8_t>);
static_assert(!std::is_default_constructible_v<Percent>);
static_assert(sizeof(Percent) == sizeof(std::uint8_t));

// uses-cert: stamp GOLD 9FB6-7A1D-1591-5D4A
TEST(Percent, AcceptsBothEndsOfTheWhole)
{
    const auto empty = Percent::make(kEmptyShare);
    const auto whole = Percent::make(kWholeShare);
    ASSERT_TRUE(empty.has_value());
    ASSERT_TRUE(whole.has_value());
    EXPECT_EQ(empty->value(), kEmptyShare);
    EXPECT_EQ(whole->value(), kWholeShare);
}

// uses-cert: stamp GOLD E9AC-8573-9C31-4E94
TEST(Percent, RefusesMoreThanTheWhole)
{
    const auto beyond = Percent::make(kBeyondShare);
    ASSERT_FALSE(beyond.has_value());
    EXPECT_EQ(beyond.error(), RangeError::AboveMax);
}

// uses-cert: stamp GOLD 19B5-1166-7D3E-5B26
TEST(Percent, BuildsConstantsAndComparesThem)
{
    constexpr auto empty = Percent::fixed(kEmptyShare);
    constexpr auto whole = Percent::fixed(kWholeShare);
    static_assert(whole.value() == kWholeShare);
    EXPECT_LT(empty, whole);
    EXPECT_NE(empty, whole);
}

}  // namespace
