// uses-cert: stamp-file GOLD 41AD-DE34-3713-1AC5
/// @file
/// Host tests of the periodic jobs of the radio task.

#include <gtest/gtest.h>

#include "fake_following_work.hpp"
#include "radio/activity_constants.hpp"
#include "radio/radio_activities.hpp"
#include "service_rig.hpp"

namespace {

using radio::kDataPollPeriod;

/// Activities over a booted service.
// uses-cert: stamp GOLD 35DE-14C2-BA26-3F17
struct Rig {
    // uses-cert: stamp GOLD 36B0-9461-3420-48CD
    Rig()
    {
        EXPECT_TRUE(radio.service
                        .handle(radio::command::Boot{radio::Band::Dab})
                        .outcome);
    }

    radio_test::ServiceRig radio;
    radio_test::FakeFollowingWork data;
    radio_test::FakeFollowingWork rds;
    radio::RadioActivities activities{{data, rds}, radio.bench.time};
};

// uses-cert: stamp GOLD AE04-2E1C-F64E-E27D
TEST(RadioActivities, ReadsOncePerPeriod)
{
    Rig rig;
    rig.activities.runDue(rig.radio.service);
    rig.activities.runDue(rig.radio.service);
    EXPECT_EQ(rig.data.runs, 1);
    EXPECT_GT(rig.activities.nextDue(), rig.radio.bench.time.now());
    rig.radio.bench.time.wait(kDataPollPeriod);
    rig.activities.runDue(rig.radio.service);
    EXPECT_EQ(rig.data.runs, 2);
}

// uses-cert: stamp GOLD 408A-B9FE-AAFC-A1B5
TEST(RadioActivities, OwesNoPeriodAfterALongPause)
{
    Rig rig;
    rig.radio.bench.time.wait(kDataPollPeriod * 2);
    rig.activities.runDue(rig.radio.service);
    rig.activities.runDue(rig.radio.service);
    EXPECT_GT(rig.activities.nextDue(), rig.radio.bench.time.now());
}

// uses-cert: stamp GOLD A2DA-0734-E2E6-ADFF
TEST(RadioActivities, ReadsAfterACommand)
{
    Rig rig;
    rig.activities.afterCommand(rig.radio.service);
    EXPECT_EQ(rig.data.runs, 1);
    EXPECT_TRUE(rig.data.followed.empty());
}

// uses-cert: stamp GOLD 9E84-9531-29C8-AE48
TEST(RadioActivities, WithTheAnalogSideOffNothingPlays)
{
    Rig rig;
    rig.radio.seams.analog.on = false;
    rig.activities.afterCommand(rig.radio.service);
    EXPECT_EQ(rig.data.runs, 0);
    ASSERT_EQ(rig.data.followed.size(), 1U);
    EXPECT_FALSE(rig.data.followed.front().service.has_value());
}

/// The RDS job has its own period and does not follow the commands.
// uses-cert: stamp GOLD 311F-3D2F-DC17-70EF
TEST(RadioActivities, ReadsTheRdsOncePerItsPeriod)
{
    Rig rig;
    rig.activities.runDue(rig.radio.service);
    rig.activities.runDue(rig.radio.service);
    rig.activities.afterCommand(rig.radio.service);
    EXPECT_EQ(rig.rds.runs, 1);
    rig.radio.bench.time.wait(radio::kRdsPollPeriod);
    rig.activities.runDue(rig.radio.service);
    rig.activities.runDue(rig.radio.service);
    EXPECT_EQ(rig.rds.runs, 2);
}

}  // namespace
