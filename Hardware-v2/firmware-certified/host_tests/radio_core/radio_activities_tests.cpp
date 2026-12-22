// uses-cert: stamp-file GOLD C326-F4DF-F94B-5E59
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
// uses-cert: stamp GOLD 5AAE-918B-E8AB-A0E2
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
    radio::RadioActivities activities{{data}, radio.bench.time};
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

// uses-cert: stamp GOLD 2F87-4F89-BF12-E1AC
TEST(RadioActivities, OwesNoPeriodAfterALongPause)
{
    Rig rig;
    rig.radio.bench.time.wait(kDataPollPeriod * 2);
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

}  // namespace
