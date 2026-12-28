// uses-cert: stamp-file GOLD 88AD-B9F4-11A0-6334
/// @file
/// Host tests of how far a seek has gone round the band.

#include <gtest/gtest.h>

#include "radio/fm_constants.hpp"
#include "radio/seek_course.hpp"

namespace {

using radio::SeekCourse;
using radio::SeekWay;
using Khz = core::Frequency<core::kHz>;

/// The bottom, the top and the channel above the bottom of the band.
constexpr Khz kBottom{radio::kFmBandBottomKhz};
constexpr Khz kTop{radio::kFmBandTopKhz};
constexpr Khz kAboveBottom{radio::kFmBandBottomKhz + radio::kFmStepKhz};
constexpr Khz kBelowTop{radio::kFmBandTopKhz - radio::kFmStepKhz};

/// Up to the top, then over the end to the bottom: one round, not more.
// uses-cert: stamp GOLD E10B-48A0-4D3D-84C6
TEST(SeekCourse, upBackToTheFirstChannelIsOneRound)
{
    SeekCourse course{SeekWay::Up};
    course.startAt(kBottom);

    course.pass(kTop);
    EXPECT_FALSE(course.isAround());
    course.pass(kBottom);

    EXPECT_FALSE(course.isAround());
    EXPECT_EQ(course.at(), kBottom);
}

/// One channel past the first after a round is around.
// uses-cert: stamp GOLD E227-412F-45DE-2E7F
TEST(SeekCourse, upPastTheFirstChannelIsAround)
{
    SeekCourse course{SeekWay::Up};
    course.startAt(kBottom);

    course.pass(kTop);
    course.pass(kAboveBottom);

    EXPECT_TRUE(course.isAround());
}

/// A seek down goes round the other way.
// uses-cert: stamp GOLD 7562-8EB2-D40A-47A4
TEST(SeekCourse, downPastTheFirstChannelIsAround)
{
    SeekCourse course{SeekWay::Down};
    course.startAt(kTop);

    course.pass(kBottom);
    EXPECT_FALSE(course.isAround());
    course.pass(kBelowTop);

    EXPECT_TRUE(course.isAround());
    EXPECT_EQ(course.way(), SeekWay::Down);
}

/// A seek restarted many times is still counted from its first channel.
// uses-cert: stamp GOLD 2EB1-A545-BEB8-D059
TEST(SeekCourse, aRestartedCourseKeepsWhatWasGone)
{
    SeekCourse course{SeekWay::Up};
    course.startAt(kAboveBottom);

    course.pass(kBelowTop);
    course.pass(kBelowTop);
    course.pass(kTop);
    EXPECT_FALSE(course.isAround());
    course.pass(kAboveBottom);
    EXPECT_FALSE(course.isAround());
    course.pass(kBelowTop);

    EXPECT_TRUE(course.isAround());
}

/// A new start forgets the way gone.
// uses-cert: stamp GOLD 8CBE-76E4-1759-A6AC
TEST(SeekCourse, aNewStartForgetsTheWayGone)
{
    SeekCourse course{SeekWay::Up};
    course.startAt(kAboveBottom);
    course.pass(kTop);
    course.pass(kTop);
    course.pass(kBottom);
    course.pass(kTop);
    ASSERT_TRUE(course.isAround());

    course.startAt(kTop);

    EXPECT_FALSE(course.isAround());
    EXPECT_EQ(course.at(), kTop);
}

}  // namespace
