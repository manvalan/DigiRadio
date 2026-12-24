// uses-cert: stamp-file GOLD 9510-8C66-8821-015F
/// @file
/// Host tests of the EUI-64 identity.

#include <gtest/gtest.h>

#include <algorithm>

#include "storage/eui64.hpp"
#include "storage_test_constants.hpp"

namespace {

using platform::PlatformError;
using storage::Eui64;

// uses-cert: stamp GOLD AD7F-64B4-3ADA-4BF9
TEST(Eui64, KeepsTheBytesOfARealRead)
{
    const auto eui = Eui64::parse(storage_test::kEui);
    ASSERT_TRUE(eui.has_value());
    EXPECT_TRUE(std::ranges::equal(eui->bytes(), storage_test::kEui));
}

// uses-cert: stamp GOLD A7AA-75E4-53C6-7D53
TEST(Eui64, WritesLowerCaseTextWithColons)
{
    const auto eui = Eui64::parse(storage_test::kEui);
    ASSERT_TRUE(eui.has_value());
    const auto text = eui->toText();
    EXPECT_EQ(text.back(), '\0');
    EXPECT_STREQ(text.data(), storage_test::kEuiText);
}

// uses-cert: stamp GOLD 1FC9-5E38-64D1-27F4
TEST(Eui64, RefusesAnErasedRead)
{
    EXPECT_EQ(Eui64::parse(storage_test::kEuiHigh).error(),
              PlatformError::BadArgument);
}

// uses-cert: stamp GOLD D400-5328-07BD-0977
TEST(Eui64, RefusesAReadHeldLow)
{
    EXPECT_EQ(Eui64::parse(storage_test::kEuiLow).error(),
              PlatformError::BadArgument);
}

// uses-cert: stamp GOLD 5362-B954-A18B-94CC
TEST(Eui64, AcceptsAValueWithOneByteThatIsNotBlank)
{
    EXPECT_TRUE(Eui64::parse(storage_test::kEuiAlmostHigh));
    EXPECT_TRUE(Eui64::parse(storage_test::kEuiAlmostLow));
}

}  // namespace
