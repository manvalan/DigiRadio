// uses-cert: stamp-file GOLD EDBE-8965-6F76-E807
/// @file
/// Host tests of the charge current limit.

#include <gtest/gtest.h>

#include "power/charge_limit.hpp"
#include "power_core_test_constants.hpp"

namespace {

using platform::PlatformError;
using power::ChargeLimit;

/// The limit asked for the milliamps.
// uses-cert: stamp GOLD 117C-F738-1317-F465
auto makeLimit(std::int32_t ma)
{
    return ChargeLimit::make(core::Current<core::mA>{ma});
}

/// Expects that the request is refused as a bad argument.
// uses-cert: stamp GOLD AED7-3D31-77DF-B282
void expectRefused(std::int32_t ma)
{
    const auto limit = ChargeLimit::make(core::Current<core::mA>{ma});
    ASSERT_FALSE(limit.has_value());
    EXPECT_EQ(limit.error(), PlatformError::BadArgument);
}

}  // namespace

// uses-cert: stamp GOLD F68E-F625-B723-6C8D
TEST(ChargeLimit, ZeroIsCodeZero)
{
    const auto limit = ChargeLimit::make(core::Current<core::mA>{0});
    ASSERT_TRUE(limit.has_value());
    EXPECT_EQ(limit->ichgCode().value(), 0);
}

// uses-cert: stamp GOLD DBC6-0806-E840-C985
TEST(ChargeLimit, LessThanOneStepRoundsDownToZero)
{
    const auto limit =
        ChargeLimit::make(core::Current<core::mA>{power_test::kBelowOneStepMa});
    ASSERT_TRUE(limit.has_value());
    EXPECT_EQ(limit->current().value(), 0);
}

// uses-cert: stamp GOLD F9C4-6F80-1E03-0D25
TEST(ChargeLimit, OneStepIsCodeOne)
{
    const auto limit =
        makeLimit(power_test::kOneStepMa);
    ASSERT_TRUE(limit.has_value());
    EXPECT_EQ(limit->ichgCode().value(), 1);
    EXPECT_EQ(limit->current().value(), power_test::kOneStepMa);
}

// uses-cert: stamp GOLD 6803-0DCE-EC49-20F0
TEST(ChargeLimit, BoardMaximumIsCodeSixteen)
{
    const auto limit =
        makeLimit(power_test::kExpectedMaxChargeMa);
    ASSERT_TRUE(limit.has_value());
    EXPECT_EQ(limit->ichgCode().value(), power_test::kExpectedMaxChargeCode);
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

// uses-cert: stamp GOLD 4F8D-2757-B692-8B84
TEST(ChargeLimit, ANegativeRequestIsRefused)
{
    expectRefused(-power_test::kOneStepMa);
}
