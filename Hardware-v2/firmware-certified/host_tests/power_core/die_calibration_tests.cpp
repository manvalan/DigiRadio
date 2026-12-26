// uses-cert: stamp-file GOLD D5F7-19D3-1083-827E
/// @file
/// Host tests of the reading of the factory offset of the die sensor.

#include <gtest/gtest.h>

#include "power/die_calibration.hpp"
#include "power_core_test_constants.hpp"

namespace {

using platform::PlatformError;
using power::CalibrationState;
using power::CalibrationWord;
using power::parseDieCalibration;
using Offset = core::TemperatureInterval<core::ddegC>;

// uses-cert: stamp GOLD 9270-0326-F5F1-0A61
TEST(DieCalibration, AFieldOfZeroIsAbsentWithItsWord)
{
    const auto found =
        parseDieCalibration(CalibrationWord{power_test::kCalOnlyOtherBits});
    EXPECT_EQ(found.state, CalibrationState::Absent);
    ASSERT_TRUE(found.word.has_value());
    EXPECT_EQ(found.word->bits, power_test::kCalOnlyOtherBits);
    EXPECT_FALSE(found.offset.has_value());
}

// uses-cert: stamp GOLD 30B6-F04E-15AF-B8E8
TEST(DieCalibration, AFailedReadIsAbsentWithoutAWord)
{
    const auto found =
        parseDieCalibration(std::unexpected(PlatformError::Driver));
    EXPECT_EQ(found.state, CalibrationState::Absent);
    EXPECT_FALSE(found.word.has_value());
}

// uses-cert: stamp GOLD 8540-9353-802E-5504
TEST(DieCalibration, ParsesSignAndMagnitude)
{
    const auto up =
        parseDieCalibration(CalibrationWord{power_test::kCalPlusOneAndHalf});
    ASSERT_EQ(up.state, CalibrationState::Read);
    EXPECT_EQ(*up.offset, Offset{power_test::kOneAndHalfDegree});

    const auto down =
        parseDieCalibration(CalibrationWord{power_test::kCalMinusOneAndHalf});
    ASSERT_EQ(down.state, CalibrationState::Read);
    EXPECT_EQ(*down.offset, Offset{-power_test::kOneAndHalfDegree});
}

// uses-cert: stamp GOLD F2CC-9331-2C8A-5C50
TEST(DieCalibration, ReadsOnlyTheTenBitsOfTheField)
{
    const auto found = parseDieCalibration(
        CalibrationWord{power_test::kCalPlusOneAndHalfWithOtherBits});
    ASSERT_EQ(found.state, CalibrationState::Read);
    EXPECT_EQ(*found.offset, Offset{power_test::kOneAndHalfDegree});
}

// uses-cert: stamp GOLD 2FD3-1E42-F28D-3F5F
TEST(DieCalibration, AnOffsetBeyondTheLimitIsInvalid)
{
    const auto found =
        parseDieCalibration(CalibrationWord{power_test::kCalLargest});
    EXPECT_EQ(found.state, CalibrationState::Invalid);
    EXPECT_FALSE(found.offset.has_value());

    const auto edge =
        parseDieCalibration(CalibrationWord{power_test::kCalAtTheLimit});
    EXPECT_EQ(edge.state, CalibrationState::Read);
}

}  // namespace
