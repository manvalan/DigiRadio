// uses-cert: stamp-file GOLD 509B-D2AB-8448-A1EC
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
// uses-cert: stamp GOLD 82F2-409E-694F-A44A
radio::FmSignal reading(std::int32_t ppm)
{
    return radio::FmSignal{.rssi = {radio_test::kGoodRssi},
                           .snr = core::Level<core::dB>{radio_test::kGoodSnr},
                           .carrier = {.offset =
                                           core::Deviation<core::ppm>(ppm)},
                           .validity = radio::SignalValidity::Valid};
}

/// A full set of equal readings.
// uses-cert: stamp GOLD 0C4A-6F28-3DEA-EAD9
std::vector<radio::FmSignal> steady()
{
    return {radio::kOffsetSamples, reading(kBody)};
}

/// The estimate as a number.
// uses-cert: stamp GOLD 55EA-4311-3C69-8091
std::int32_t estimated(const std::vector<radio::FmSignal>& readings)
{
    const auto result = radio::estimateOffset(readings);
    EXPECT_TRUE(result.has_value());
    return result ? result->value() : 0;
}

/// The error of an estimate.
// uses-cert: stamp GOLD A0AA-F9EA-B591-8B7E
radio::XtalError refused(const std::vector<radio::FmSignal>& readings)
{
    const auto result = radio::estimateOffset(readings);
    EXPECT_FALSE(result.has_value());
    return result ? radio::XtalError::Radio : result.error();
}

/// Makes all readings but the first count bad.
// uses-cert: stamp GOLD 87CB-AADE-A16D-E3DD
std::vector<radio::FmSignal> onlyGood(std::size_t count)
{
    auto readings = steady();
    for (std::size_t i = count; i < readings.size(); ++i) {
        readings[i].validity = radio::SignalValidity::Invalid;
    }
    return readings;
}

/// The proposed frequency for that error.
// uses-cert: stamp GOLD A0C7-5FD4-26FB-11B5
std::int32_t proposed(std::int32_t ppm)
{
    const auto next = radio::proposeCrystal(
        radio_test::kRecordParams, core::Deviation<core::ppm>(ppm));
    EXPECT_TRUE(next.has_value());
    return next ? next->crystal.value().value() : 0;
}

}  // namespace

// uses-cert: stamp GOLD 0C1D-24CC-C172-CFB2
TEST(EstimateOffset, DropsTheHighestAndTheLowest)
{
    auto readings = steady();
    for (std::size_t i = 0; i < radio_test::kOutliersPerSide; ++i) {
        readings[i] = reading(radio_test::kOutlier);
        readings[readings.size() - 1 - i] = reading(-radio_test::kOutlier);
    }
    EXPECT_EQ(estimated(readings), kBody);
}

// uses-cert: stamp GOLD 59E7-E3D5-491C-358D
TEST(EstimateOffset, NeedsEnoughGoodReadings)
{
    EXPECT_EQ(refused(onlyGood(radio_test::kTooFewGood)),
              radio::XtalError::WeakSignal);
    EXPECT_EQ(estimated(onlyGood(radio_test::kEnoughGood)), kBody);
}

// uses-cert: stamp GOLD 7610-45AF-E4F5-04B8
TEST(EstimateOffset, IgnoresReadingsThatCannotBeTrusted)
{
    auto readings = onlyGood(radio_test::kEnoughGood);
    readings[0].rssi.dbuv = radio_test::kWeakRssi;
    EXPECT_EQ(refused(readings), radio::XtalError::WeakSignal);
    readings[0] = reading(kBody);
    readings[0].snr = core::Level<core::dB>{radio_test::kWeakSnr};
    EXPECT_EQ(refused(readings), radio::XtalError::WeakSignal);
}

// uses-cert: stamp GOLD F73C-45CA-2549-2FAA
TEST(EstimateOffset, IgnoresTheAfcRailAndTheFullScale)
{
    auto readings = onlyGood(radio_test::kEnoughGood);
    readings[0].carrier.afcRail = true;
    EXPECT_EQ(refused(readings), radio::XtalError::WeakSignal);
    readings[0] = reading(radio_test::kFullScale);
    EXPECT_EQ(refused(readings), radio::XtalError::WeakSignal);
}

// uses-cert: stamp GOLD 5D9F-F642-CAB4-43B2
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

// uses-cert: stamp GOLD 4958-5787-7251-EB39
TEST(CombineStations, TakesTheMeanOfTwoThatAgree)
{
    const auto mean = radio::combineStations(
        core::Deviation<core::ppm>(radio_test::kFirstStation),
        core::Deviation<core::ppm>(radio_test::kSecondStation));
    ASSERT_TRUE(mean.has_value());
    EXPECT_EQ(mean->value(), radio_test::kStationMean);
}

// uses-cert: stamp GOLD 806B-25C7-AC65-3038
TEST(CombineStations, RefusesTwoThatDisagree)
{
    const auto mean = radio::combineStations(
        core::Deviation<core::ppm>(radio_test::kFirstStation),
        core::Deviation<core::ppm>(radio_test::kFarStation));
    ASSERT_FALSE(mean.has_value());
    EXPECT_EQ(mean.error(), radio::XtalError::StationsDisagree);
}

// uses-cert: stamp GOLD 0B03-E242-5D18-5E9F
TEST(ProposeCrystal, MovesAgainstTheMeasuredError)
{
    EXPECT_EQ(proposed(radio_test::kMeasured), radio_test::kCorrected);
    EXPECT_EQ(proposed(-radio_test::kMeasured),
              radio_test::kNegativeCorrected);
    EXPECT_EQ(proposed(radio_test::kSmallMeasured),
              radio_test::kSmallCorrected);
}

// uses-cert: stamp GOLD B4E6-79CC-ABED-DF45
TEST(ProposeCrystal, LeavesASmallErrorAsItIs)
{
    EXPECT_EQ(proposed(radio_test::kUnchanged), radio_test::kRecordHertz);
}

// uses-cert: stamp GOLD 298F-F7E4-9393-227D
TEST(ProposeCrystal, KeepsBiasAndTrim)
{
    const auto next = radio::proposeCrystal(
        radio_test::kRecordParams,
        core::Deviation<core::ppm>(radio_test::kMeasured));
    ASSERT_TRUE(next.has_value());
    EXPECT_EQ(next->bias, radio_test::kRecordParams.bias);
    EXPECT_EQ(next->trim, radio_test::kRecordParams.trim);
}

// uses-cert: stamp GOLD 6B67-F2EE-4901-7D3A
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

// uses-cert: stamp GOLD 396D-6C4B-9E11-B9CE
TEST(EstimateOffset, IgnoresTheBottomOfTheFieldWithoutTheRailFlag)
{
    auto readings = onlyGood(radio_test::kEnoughGood);
    readings[0] = reading(radio_test::kBottomScale);
    EXPECT_EQ(refused(readings), radio::XtalError::WeakSignal);
}

// uses-cert: stamp GOLD CECB-95C8-16A3-CCE5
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
