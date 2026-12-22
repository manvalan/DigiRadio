// uses-cert: stamp-file GOLD 774B-310F-477C-8FE5
/// @file
/// Host tests of the EUI-64 identity.

#include <gtest/gtest.h>

#include <algorithm>

#include "storage/eui64.hpp"
#include "storage_test_constants.hpp"

namespace {

using platform::PlatformError;
using storage::Eui64;

// uses-cert: stamp GOLD 9C2F-96C8-FE3C-7CA4
TEST(Eui64, KeepsTheBytesOfARealRead)
{
    const auto eui = Eui64::parse(storage_test::kEui);
    ASSERT_TRUE(eui.has_value());
    EXPECT_TRUE(std::ranges::equal(eui->bytes(), storage_test::kEui));
}

// uses-cert: stamp GOLD 3183-539F-CC86-BB59
TEST(Eui64, WritesLowerCaseTextWithColons)
{
    const auto eui = Eui64::parse(storage_test::kEui);
    ASSERT_TRUE(eui.has_value());
    const auto text = eui->toText();
    EXPECT_EQ(text.back(), '\0');
    EXPECT_STREQ(text.data(), storage_test::kEuiText);
}

// uses-cert: stamp GOLD 5AAF-A7CE-6D8C-6E65
TEST(Eui64, RefusesAnErasedRead)
{
    EXPECT_EQ(Eui64::parse(storage_test::kEuiHigh).error(),
              PlatformError::BadArgument);
}

// uses-cert: stamp GOLD 8A74-B4EB-1DA0-3C3D
TEST(Eui64, RefusesAReadHeldLow)
{
    EXPECT_EQ(Eui64::parse(storage_test::kEuiLow).error(),
              PlatformError::BadArgument);
}

// uses-cert: stamp GOLD DF1C-C28E-9ADC-F061
TEST(Eui64, AcceptsAValueWithOneByteThatIsNotBlank)
{
    EXPECT_TRUE(Eui64::parse(storage_test::kEuiAlmostHigh));
    EXPECT_TRUE(Eui64::parse(storage_test::kEuiAlmostLow));
}

}  // namespace
