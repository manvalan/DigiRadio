// uses-cert: stamp-file GOLD F2D0-2FCE-8182-BD53
/// @file
/// Host tests of the periodic jobs of the radio task.

#include <gtest/gtest.h>

#include "fake_following_work.hpp"
#include "fake_slide_parts.hpp"
#include "radio/activity_constants.hpp"
#include "radio/follow_constants.hpp"
#include "radio/radio_activities.hpp"
#include "service_rig.hpp"

namespace {

using radio::kDataPollPeriod;

/// Activities over a booted service.
// uses-cert: stamp GOLD 3992-5648-757B-6ACC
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
    radio_test::FakeFollowingWork follow;
    radio_test::FakeTicker slides;
    radio::RadioActivities activities{{data, rds, follow, slides},
                                      radio.bench.time};

    /// Gives every job that is due its turn.
    // uses-cert: stamp GOLD 561C-7245-24FB-6AEC
    void runAllDue()
    {
        for (std::size_t job = 0; job < radio::kPeriodicJobs; ++job) {
            activities.runDue(radio.service);
        }
    }
};

// uses-cert: stamp GOLD 5051-A5C8-2946-DAA0
TEST(RadioActivities, ReadsOncePerPeriod)
{
    Rig rig;
    rig.runAllDue();
    EXPECT_EQ(rig.data.runs, 1);
    EXPECT_GT(rig.activities.nextDue(), rig.radio.bench.time.now());
    rig.radio.bench.time.wait(kDataPollPeriod);
    rig.runAllDue();
    EXPECT_EQ(rig.data.runs, 2);
}

// uses-cert: stamp GOLD 8208-7685-5D9D-985D
TEST(RadioActivities, OwesNoPeriodAfterALongPause)
{
    Rig rig;
    rig.radio.bench.time.wait(kDataPollPeriod * 2);
    rig.runAllDue();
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
// uses-cert: stamp GOLD 86B4-74C0-0F39-04DB
TEST(RadioActivities, ReadsTheRdsOncePerItsPeriod)
{
    Rig rig;
    rig.runAllDue();
    rig.activities.afterCommand(rig.radio.service);
    EXPECT_EQ(rig.rds.runs, 1);
    rig.radio.bench.time.wait(radio::kRdsPollPeriod);
    rig.runAllDue();
    EXPECT_EQ(rig.rds.runs, 2);
}

/// An idle follower gets no turn before a command, a busy one does, and
/// both are told of it.
// uses-cert: stamp GOLD 3A5E-0DE5-32A0-9119
TEST(RadioActivities, OnlyABusyFollowerGetsATurnBeforeACommand)
{
    Rig rig;
    const radio::RadioCommand command{radio::command::Refresh{}};
    rig.activities.beforeCommand(rig.radio.service, command);
    EXPECT_EQ(rig.follow.runs, 0);
    rig.follow.busy = true;
    rig.activities.beforeCommand(rig.radio.service, command);
    EXPECT_EQ(rig.follow.runs, 1);
    EXPECT_EQ(rig.follow.prepared, 2);
}

/// The follower says how soon it wants its next turn.
// uses-cert: stamp GOLD 23DF-E759-0D39-B29A
TEST(RadioActivities, AHurriedFollowerRunsSooner)
{
    Rig rig;
    rig.follow.hurry = radio::kFollowStepPeriod;
    rig.runAllDue();
    rig.radio.bench.time.wait(radio::kFollowStepPeriod);
    rig.runAllDue();
    EXPECT_EQ(rig.follow.runs, 2);
}

// uses-cert: stamp GOLD 0296-D0B1-BCB5-8387
TEST(RadioActivities, TicksAtEveryWake)
{
    Rig rig;
    rig.activities.runDue(rig.radio.service);
    rig.activities.runDue(rig.radio.service);
    EXPECT_EQ(rig.slides.ticks, 2);
}

}  // namespace
