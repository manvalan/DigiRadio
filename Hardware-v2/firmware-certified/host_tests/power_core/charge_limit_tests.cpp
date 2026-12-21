// uses-cert: stamp-file GOLD D98F-1AC9-6497-95FA
/// @file
/// Host tests of the charge current limit.

#include <gtest/gtest.h>

#include "power/charge_limit.hpp"
#include "power_core_test_constants.hpp"

namespace {

using platform::PlatformError;
using power::ChargeLimit;

/// Expects that the request is refused as a bad argument.
// uses-cert: stamp GOLD B0CA-9625-CAE7-F25A
void expectRefused(std::uint32_t ma)
{
    const auto limit = ChargeLimit::fromMilliamps(ma);
    ASSERT_FALSE(limit.has_value());
    EXPECT_EQ(limit.error(), PlatformError::BadArgument);
}

}  // namespace

// uses-cert: stamp GOLD B596-24E7-E123-A737
TEST(ChargeLimit, ZeroIsCodeZero)
{
    const auto limit = ChargeLimit::fromMilliamps(0);
    ASSERT_TRUE(limit.has_value());
    EXPECT_EQ(limit->ichgCode(), 0);
}

// uses-cert: stamp GOLD A0DE-DEF9-CD83-DAAA
TEST(ChargeLimit, LessThanOneStepRoundsDownToZero)
{
    const auto limit =
        ChargeLimit::fromMilliamps(power_test::kBelowOneStepMa);
    ASSERT_TRUE(limit.has_value());
    EXPECT_EQ(limit->milliamps(), 0U);
}

// uses-cert: stamp GOLD 9854-2730-5FCA-8236
TEST(ChargeLimit, OneStepIsCodeOne)
{
    const auto limit = ChargeLimit::fromMilliamps(power_test::kOneStepMa);
    ASSERT_TRUE(limit.has_value());
    EXPECT_EQ(limit->ichgCode(), 1);
    EXPECT_EQ(limit->milliamps(), power_test::kOneStepMa);
}

// uses-cert: stamp GOLD 9498-CBDB-2D79-DA93
TEST(ChargeLimit, BoardMaximumIsCodeSixteen)
{
    const auto limit =
        ChargeLimit::fromMilliamps(power_test::kExpectedMaxChargeMa);
    ASSERT_TRUE(limit.has_value());
    EXPECT_EQ(limit->ichgCode(), power_test::kExpectedMaxChargeCode);
}

// uses-cert: stamp GOLD 78FA-23B7-423E-2D03
TEST(ChargeLimit, OneAboveTheMaximumIsRefused)
{
    expectRefused(power_test::kAboveMaxChargeMa);
}

// uses-cert: stamp GOLD D613-D7FB-FFD2-0060
TEST(ChargeLimit, ChipDefaultCurrentIsRefused)
{
    expectRefused(power_test::kChipDefaultChargeMa);
}
