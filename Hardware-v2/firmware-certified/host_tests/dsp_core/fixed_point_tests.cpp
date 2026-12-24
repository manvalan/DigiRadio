// uses-cert: stamp-file GOLD 1482-2E83-210B-0BB3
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
// uses-cert: stamp GOLD 51C1-CD5E-4D93-C971
TEST(FixedPoint, KnownWords)
{
    EXPECT_EQ(dsp::toFixed824(dsp::test::kUnity), dsp::test::kOneFixed);
    EXPECT_EQ(dsp::toFixed824(0.0), 0);
    EXPECT_EQ(dsp::toFixed824(dsp::test::kMinusUnity),
              dsp::test::kMinusOneFixed);
}

/// Values beyond the range stop at its ends.
// uses-cert: stamp GOLD CF55-BF2E-9B0C-918F
TEST(FixedPoint, OutOfRangeSaturates)
{
    EXPECT_EQ(dsp::toFixed824(dsp::test::kFarAboveRange),
              std::numeric_limits<std::int32_t>::max());
    EXPECT_EQ(dsp::toFixed824(dsp::test::kFarBelowRange),
              std::numeric_limits<std::int32_t>::min());
}

/// NaN and infinity are refused.
// uses-cert: stamp GOLD 593D-DFBD-2A52-21B5
TEST(FixedPoint, NonFiniteLinearIsRefused)
{
    for (const double value : {kNan, kInf, -kInf}) {
        const auto result = dsp::toFixed824(value);
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error(), dsp::DspError::BadArgument);
    }
}

/// A converted value comes back within one LSB.
// uses-cert: stamp GOLD 021B-6896-6B98-55F2
TEST(FixedPoint, RoundTripStaysWithinOneLsb)
{
    for (const double value : dsp::test::kRoundTripValues) {
        const auto raw = dsp::toFixed824(value);
        ASSERT_TRUE(raw.has_value());
        EXPECT_NEAR(dsp::fromFixed824(*raw), value, dsp::test::kOneLsb);
    }
}

/// 0 dB is unity and -6.02 dB is one half.
// uses-cert: stamp GOLD C724-2D7A-242F-49CF
TEST(FixedGain, KnownGains)
{
    EXPECT_EQ(dsp::gainDbToFixed824(dsp::test::kUnityGainDb),
              dsp::test::kOneFixed);
    const auto half = dsp::gainDbToFixed824(dsp::test::kHalfGainDb);
    ASSERT_TRUE(half.has_value());
    EXPECT_NEAR(*half, dsp::test::kHalfFixed, dsp::test::kGainToleranceLsb);
}

/// The highest gain passes; anything above it is refused, never clamped.
// uses-cert: stamp GOLD ECAB-5C39-746F-ECB8
TEST(FixedGain, AboveTheMaximumIsRefused)
{
    EXPECT_TRUE(
        dsp::gainDbToFixed824(dsp::test::kMaxAcceptedGainDb).has_value());
    const auto result = dsp::gainDbToFixed824(dsp::test::kAboveMaxGainDb);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), dsp::DspError::BadArgument);
}

/// NaN and infinity are refused, also minus infinity.
// uses-cert: stamp GOLD D1FC-8C48-B0C6-2EBD
TEST(FixedGain, NonFiniteGainIsRefused)
{
    for (const double db : {kNan, kInf, -kInf}) {
        const auto result = dsp::gainDbToFixed824(db);
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error(), dsp::DspError::BadArgument);
    }
}

/// A very low gain is silence, not an error.
// uses-cert: stamp GOLD 5F5E-42BC-56F8-605A
TEST(FixedGain, VeryLowGainIsSilence)
{
    EXPECT_EQ(dsp::gainDbToFixed824(dsp::test::kVeryLowGainDb), 0);
}
