// uses-cert: stamp-file GOLD D0D1-C4A8-830C-695A
/// @file
/// Host tests of the 8.24 fixed point used by the ADAU1452 parameter cells.

#include <cstdint>
#include <limits>

#include <gtest/gtest.h>

#include "dsp/fixed_point.hpp"
#include "dsp_test_constants.hpp"

namespace {

constexpr double kNan = std::numeric_limits<double>::quiet_NaN();
constexpr double kInf = std::numeric_limits<double>::infinity();

}  // namespace

/// Unity, zero and minus unity give the words SigmaStudio writes.
// uses-cert: stamp GOLD 959F-8DAC-6128-6358
TEST(FixedPoint, KnownWords)
{
    EXPECT_EQ(dsp::toFixed824(dsp::test::kUnity), dsp::test::kOneFixed);
    EXPECT_EQ(dsp::toFixed824(0.0), 0);
    EXPECT_EQ(dsp::toFixed824(dsp::test::kMinusUnity),
              dsp::test::kMinusOneFixed);
}

/// Values beyond the range stop at its ends.
// uses-cert: stamp GOLD 79E6-9193-1D9E-EC04
TEST(FixedPoint, OutOfRangeSaturates)
{
    EXPECT_EQ(dsp::toFixed824(dsp::test::kFarAboveRange),
              std::numeric_limits<std::int32_t>::max());
    EXPECT_EQ(dsp::toFixed824(dsp::test::kFarBelowRange),
              std::numeric_limits<std::int32_t>::min());
}

/// NaN and infinity are refused.
// uses-cert: stamp GOLD 8DB2-0F69-D8BB-EFC6
TEST(FixedPoint, NonFiniteLinearIsRefused)
{
    for (const double value : {kNan, kInf, -kInf}) {
        const auto result = dsp::toFixed824(value);
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error(), dsp::DspError::BadArgument);
    }
}

/// A converted value comes back within one LSB.
// uses-cert: stamp GOLD CD8E-A9F6-74E1-1EB9
TEST(FixedPoint, RoundTripStaysWithinOneLsb)
{
    for (const double value : dsp::test::kRoundTripValues) {
        const auto raw = dsp::toFixed824(value);
        ASSERT_TRUE(raw.has_value());
        EXPECT_NEAR(dsp::fromFixed824(*raw), value, dsp::test::kOneLsb);
    }
}

/// 0 dB is unity and -6.02 dB is one half.
// uses-cert: stamp GOLD C7C8-5967-BAD9-A4FB
TEST(FixedGain, KnownGains)
{
    EXPECT_EQ(dsp::gainDbToFixed824(dsp::test::kUnityGainDb),
              dsp::test::kOneFixed);
    const auto half = dsp::gainDbToFixed824(dsp::test::kHalfGainDb);
    ASSERT_TRUE(half.has_value());
    EXPECT_NEAR(*half, dsp::test::kHalfFixed, dsp::test::kGainToleranceLsb);
}

/// The highest gain passes; anything above it is refused, never clamped.
// uses-cert: stamp GOLD 4CF6-DD01-9B23-AB2D
TEST(FixedGain, AboveTheMaximumIsRefused)
{
    EXPECT_TRUE(
        dsp::gainDbToFixed824(dsp::test::kMaxAcceptedGainDb).has_value());
    const auto result = dsp::gainDbToFixed824(dsp::test::kAboveMaxGainDb);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), dsp::DspError::BadArgument);
}

/// NaN and infinity are refused, also minus infinity.
// uses-cert: stamp GOLD EE06-EE28-816A-F99C
TEST(FixedGain, NonFiniteGainIsRefused)
{
    for (const double db : {kNan, kInf, -kInf}) {
        const auto result = dsp::gainDbToFixed824(db);
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error(), dsp::DspError::BadArgument);
    }
}

/// A very low gain is silence, not an error.
// uses-cert: stamp GOLD 9D6F-637E-1729-B6BE
TEST(FixedGain, VeryLowGainIsSilence)
{
    EXPECT_EQ(dsp::gainDbToFixed824(dsp::test::kVeryLowGainDb), 0);
}
