// uses-cert: stamp-file GOLD 9489-5A1E-281B-3C54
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
// uses-cert: stamp GOLD 8417-7038-ABF9-6E3B
struct Rig {
    // uses-cert: stamp GOLD 2928-63A8-3274-B790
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
    // uses-cert: stamp GOLD ED80-A5B7-CBA6-388D
    void runAllDue()
    {
        for (std::size_t job = 0; job < radio::kPeriodicJobs; ++job) {
            activities.runDue(radio.service);
        }
    }
};

// uses-cert: stamp GOLD 401E-0513-4DBB-4140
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

// uses-cert: stamp GOLD B116-FB5E-A680-2134
TEST(RadioActivities, OwesNoPeriodAfterALongPause)
{
    Rig rig;
    rig.radio.bench.time.wait(kDataPollPeriod * 2);
    rig.runAllDue();
    EXPECT_GT(rig.activities.nextDue(), rig.radio.bench.time.now());
}

// uses-cert: stamp GOLD 8281-7459-B5CC-1524
TEST(RadioActivities, ReadsAfterACommand)
{
    Rig rig;
    rig.activities.afterCommand(rig.radio.service);
    EXPECT_EQ(rig.data.runs, 1);
    EXPECT_TRUE(rig.data.followed.empty());
}

// uses-cert: stamp GOLD E8E6-A247-D2DD-6E8E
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
// uses-cert: stamp GOLD E14D-21E2-8170-E6EB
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
// uses-cert: stamp GOLD 65D7-BDE3-F411-B697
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
// uses-cert: stamp GOLD F27F-30BB-C640-95FF
TEST(RadioActivities, AHurriedFollowerRunsSooner)
{
    Rig rig;
    rig.follow.hurry = radio::kFollowStepPeriod;
    rig.runAllDue();
    rig.radio.bench.time.wait(radio::kFollowStepPeriod);
    rig.runAllDue();
    EXPECT_EQ(rig.follow.runs, 2);
}

// uses-cert: stamp GOLD FB8E-BAC3-F7ED-965C
TEST(RadioActivities, TicksAtEveryWake)
{
    Rig rig;
    rig.activities.runDue(rig.radio.service);
    rig.activities.runDue(rig.radio.service);
    EXPECT_EQ(rig.slides.ticks, 2);
}

}  // namespace
