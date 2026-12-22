// uses-cert: stamp-file GOLD 4157-93AE-2C11-82A7
/// @file
/// Tests of the pure calculations of the calibration.

#include <gtest/gtest.h>

#include <vector>

#include "crystal_math_values.hpp"
#include "radio/crystal_constants.hpp"
#include "radio/crystal_math.hpp"
#include "xtal_record_values.hpp"

namespace {

using radio_test::kBody;

/// A good reading with that error.
// uses-cert: stamp GOLD 2B21-A84B-D52C-6D0F
radio::FmSignal reading(std::int32_t ppm)
{
    return radio::FmSignal{.rssi = {radio_test::kGoodRssi},
                           .snr = core::Level<core::dB>{radio_test::kGoodSnr},
                           .freqOffset = core::Deviation<core::ppm>(ppm),
                           .validity = radio::SignalValidity::Valid};
}

/// A full set of equal readings.
// uses-cert: stamp GOLD 9866-DD41-1811-C452
std::vector<radio::FmSignal> steady()
{
    return {radio::kOffsetSamples, reading(kBody)};
}

/// The estimate as a number.
// uses-cert: stamp GOLD 1039-1186-E326-9DA8
std::int32_t estimated(const std::vector<radio::FmSignal>& readings)
{
    const auto result = radio::estimateOffset(readings);
    EXPECT_TRUE(result.has_value());
    return result ? result->value() : 0;
}

/// The error of an estimate.
// uses-cert: stamp GOLD 5C23-3AC5-2AFC-0965
radio::XtalError refused(const std::vector<radio::FmSignal>& readings)
{
    const auto result = radio::estimateOffset(readings);
    EXPECT_FALSE(result.has_value());
    return result ? radio::XtalError::Radio : result.error();
}

/// Makes all readings but the first count bad.
// uses-cert: stamp GOLD 567E-A907-9AF7-2A36
std::vector<radio::FmSignal> onlyGood(std::size_t count)
{
    auto readings = steady();
    for (std::size_t i = count; i < readings.size(); ++i) {
        readings[i].validity = radio::SignalValidity::Invalid;
    }
    return readings;
}

/// The proposed frequency for that error.
// uses-cert: stamp GOLD 6C04-89C9-6DC4-3117
std::int32_t proposed(std::int32_t ppm)
{
    const auto next = radio::proposeCrystal(
        radio_test::kRecordParams, core::Deviation<core::ppm>(ppm));
    EXPECT_TRUE(next.has_value());
    return next ? next->crystal.value().value() : 0;
}

}  // namespace

// uses-cert: stamp GOLD E99D-9C51-1785-D2E3
TEST(EstimateOffset, DropsTheHighestAndTheLowest)
{
    auto readings = steady();
    for (std::size_t i = 0; i < radio_test::kOutliersPerSide; ++i) {
        readings[i] = reading(radio_test::kOutlier);
        readings[readings.size() - 1 - i] = reading(-radio_test::kOutlier);
    }
    EXPECT_EQ(estimated(readings), kBody);
}

// uses-cert: stamp GOLD A7FC-8A18-6EC1-E23F
TEST(EstimateOffset, NeedsEnoughGoodReadings)
{
    EXPECT_EQ(refused(onlyGood(radio_test::kTooFewGood)),
              radio::XtalError::WeakSignal);
    EXPECT_EQ(estimated(onlyGood(radio_test::kEnoughGood)), kBody);
}

// uses-cert: stamp GOLD C20F-2AB6-1B28-2EA7
TEST(EstimateOffset, IgnoresReadingsThatCannotBeTrusted)
{
    auto readings = onlyGood(radio_test::kEnoughGood);
    readings[0].rssi.dbuv = radio_test::kWeakRssi;
    EXPECT_EQ(refused(readings), radio::XtalError::WeakSignal);
    readings[0] = reading(kBody);
    readings[0].snr = core::Level<core::dB>{radio_test::kWeakSnr};
    EXPECT_EQ(refused(readings), radio::XtalError::WeakSignal);
}

// uses-cert: stamp GOLD D34B-8F8D-D4F9-6E1B
TEST(EstimateOffset, IgnoresTheAfcRailAndTheFullScale)
{
    auto readings = onlyGood(radio_test::kEnoughGood);
    readings[0].afcRail = true;
    EXPECT_EQ(refused(readings), radio::XtalError::WeakSignal);
    readings[0] = reading(radio_test::kFullScale);
    EXPECT_EQ(refused(readings), radio::XtalError::WeakSignal);
}

// uses-cert: stamp GOLD 1D97-EAD0-0B23-4AD4
TEST(EstimateOffset, RefusesReadingsThatSpreadTooMuch)
{
    auto readings = steady();
    const std::size_t half = readings.size() / 2;
    for (std::size_t i = 0; i < half; ++i) {
        readings[i] = reading(kBody + radio_test::kWideSpread);
    }
    EXPECT_TRUE(radio::estimateOffset(readings).has_value());
    for (std::size_t i = 0; i < half; ++i) {
        readings[i] = reading(kBody + radio_test::kTooWideSpread);
    }
    EXPECT_EQ(refused(readings), radio::XtalError::Unstable);
}

// uses-cert: stamp GOLD 4309-FC70-71B4-4ED2
TEST(CombineStations, TakesTheMeanOfTwoThatAgree)
{
    const auto mean = radio::combineStations(
        core::Deviation<core::ppm>(radio_test::kFirstStation),
        core::Deviation<core::ppm>(radio_test::kSecondStation));
    ASSERT_TRUE(mean.has_value());
    EXPECT_EQ(mean->value(), radio_test::kStationMean);
}

// uses-cert: stamp GOLD E9DE-1344-0A42-4B8B
TEST(CombineStations, RefusesTwoThatDisagree)
{
    const auto mean = radio::combineStations(
        core::Deviation<core::ppm>(radio_test::kFirstStation),
        core::Deviation<core::ppm>(radio_test::kFarStation));
    ASSERT_FALSE(mean.has_value());
    EXPECT_EQ(mean.error(), radio::XtalError::StationsDisagree);
}

// uses-cert: stamp GOLD 3AF7-87A5-D1C9-0E40
TEST(ProposeCrystal, MovesAgainstTheMeasuredError)
{
    EXPECT_EQ(proposed(radio_test::kMeasured), radio_test::kCorrected);
    EXPECT_EQ(proposed(-radio_test::kMeasured),
              radio_test::kNegativeCorrected);
    EXPECT_EQ(proposed(radio_test::kSmallMeasured),
              radio_test::kSmallCorrected);
}

// uses-cert: stamp GOLD 4B9E-684E-F554-DA1E
TEST(ProposeCrystal, LeavesASmallErrorAsItIs)
{
    EXPECT_EQ(proposed(radio_test::kUnchanged), radio_test::kRecordHertz);
}

// uses-cert: stamp GOLD ACFB-D128-511E-B40C
TEST(ProposeCrystal, KeepsBiasAndTrim)
{
    const auto next = radio::proposeCrystal(
        radio_test::kRecordParams,
        core::Deviation<core::ppm>(radio_test::kMeasured));
    ASSERT_TRUE(next.has_value());
    EXPECT_EQ(next->bias, radio_test::kRecordParams.bias);
    EXPECT_EQ(next->trim, radio_test::kRecordParams.trim);
}

// uses-cert: stamp GOLD 967B-8B1E-914B-FBFA
TEST(ProposeCrystal, RefusesAnImplausibleMeasureOrFrequency)
{
    const auto far = radio::proposeCrystal(
        radio_test::kRecordParams,
        core::Deviation<core::ppm>(radio_test::kImplausible));
    ASSERT_FALSE(far.has_value());
    EXPECT_EQ(far.error(), radio::XtalError::OutOfLimits);
    auto high = radio_test::kRecordParams;
    high.crystal = radio::CrystalFrequency::fixed(
        core::Frequency<core::Hz>(radio_test::kNearTopHertz));
    const auto beyond = radio::proposeCrystal(
        high, core::Deviation<core::ppm>(radio_test::kPushesAboveTop));
    ASSERT_FALSE(beyond.has_value());
    EXPECT_EQ(beyond.error(), radio::XtalError::OutOfLimits);
}

// uses-cert: stamp GOLD BCA5-A97E-A2F1-A807
TEST(EstimateOffset, IgnoresTheBottomOfTheFieldWithoutTheRailFlag)
{
    auto readings = onlyGood(radio_test::kEnoughGood);
    readings[0] = reading(radio_test::kBottomScale);
    EXPECT_EQ(refused(readings), radio::XtalError::WeakSignal);
}

// uses-cert: stamp GOLD F18F-8E5E-EA27-E6F6
TEST(ProposeCrystal, RefusesAnImplausibleMeasureThatStaysInRange)
{
    auto high = radio_test::kRecordParams;
    high.crystal = radio::CrystalFrequency::fixed(
        core::Frequency<core::Hz>(radio_test::kNearTopHertz));
    const auto next = radio::proposeCrystal(
        high, core::Deviation<core::ppm>(radio_test::kImplausible));
    ASSERT_FALSE(next.has_value());
    EXPECT_EQ(next.error(), radio::XtalError::OutOfLimits);
}
