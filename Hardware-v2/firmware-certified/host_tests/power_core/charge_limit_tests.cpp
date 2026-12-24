// uses-cert: stamp-file GOLD BD8E-5F2B-04C5-4686
/// @file
/// Host tests of the charge current limit.

#include <gtest/gtest.h>

#include "power/charge_limit.hpp"
#include "power_core_test_constants.hpp"

namespace {

using platform::PlatformError;
using power::ChargeLimit;

/// The limit asked for the milliamps.
// uses-cert: stamp GOLD 7954-E735-F35E-98F7
auto makeLimit(std::int32_t ma)
{
    return ChargeLimit::make(core::Current<core::mA>{ma});
}

/// Expects that the request is refused as a bad argument.
// uses-cert: stamp GOLD 04BB-5298-3A05-04E5
void expectRefused(std::int32_t ma)
{
    const auto limit = ChargeLimit::make(core::Current<core::mA>{ma});
    ASSERT_FALSE(limit.has_value());
    EXPECT_EQ(limit.error(), PlatformError::BadArgument);
}

}  // namespace

// uses-cert: stamp GOLD 5653-256D-C762-3114
TEST(ChargeLimit, ZeroIsCodeZero)
{
    const auto limit = ChargeLimit::make(core::Current<core::mA>{0});
    ASSERT_TRUE(limit.has_value());
    EXPECT_EQ(limit->ichgCode().value(), 0);
}

// uses-cert: stamp GOLD 9F9E-A409-DEF6-BA70
TEST(ChargeLimit, LessThanOneStepRoundsDownToZero)
{
    const auto limit =
        ChargeLimit::make(core::Current<core::mA>{power_test::kBelowOneStepMa});
    ASSERT_TRUE(limit.has_value());
    EXPECT_EQ(limit->current().value(), 0);
}

// uses-cert: stamp GOLD C869-CD84-D581-4C0A
TEST(ChargeLimit, OneStepIsCodeOne)
{
    const auto limit =
        makeLimit(power_test::kOneStepMa);
    ASSERT_TRUE(limit.has_value());
    EXPECT_EQ(limit->ichgCode().value(), 1);
    EXPECT_EQ(limit->current().value(), power_test::kOneStepMa);
}

// uses-cert: stamp GOLD 4247-939C-582E-F0E0
TEST(ChargeLimit, BoardMaximumIsCodeSixteen)
{
    const auto limit =
        makeLimit(power_test::kExpectedMaxChargeMa);
    ASSERT_TRUE(limit.has_value());
    EXPECT_EQ(limit->ichgCode().value(), power_test::kExpectedMaxChargeCode);
}

// uses-cert: stamp GOLD 2F0E-EA35-6501-1BAC
TEST(ChargeLimit, OneAboveTheMaximumIsRefused)
{
    expectRefused(power_test::kAboveMaxChargeMa);
}

// uses-cert: stamp GOLD EB87-7C2D-555E-AAF3
TEST(ChargeLimit, ChipDefaultCurrentIsRefused)
{
    expectRefused(power_test::kChipDefaultChargeMa);
}

// uses-cert: stamp GOLD 2067-69D1-377E-FAE6
TEST(ChargeLimit, ANegativeRequestIsRefused)
{
    expectRefused(-power_test::kOneStepMa);
}
