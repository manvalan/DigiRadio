// uses-cert: stamp-file GOLD 32BB-1D13-8BC6-3B00
/// @file
/// Host tests of the memory of whether the gauge answered after the boot.

#include <gtest/gtest.h>

#include "power/gauge_at_start.hpp"
#include "power/power_constants.hpp"

namespace {

using power::GaugeAtStart;
using power::GaugeAtStartState;
using power::GaugePresence;
using power::kGaugeStartWindow;
using Instant = core::Instant<core::ms>;

const Instant kBoot{core::Delay<core::ms>{0}};
const Instant kWindowEnd{kGaugeStartWindow};
const Instant kJustBeforeTheEnd = kWindowEnd - core::Delay<core::ms>{1};
const Instant kWellAfter = kWindowEnd + kGaugeStartWindow;

// uses-cert: stamp GOLD B3FF-9B1E-3CF1-E91A
TEST(GaugeAtStart, IsPendingBeforeAnyRound)
{
    const GaugeAtStart latch;
    EXPECT_EQ(latch.state(), GaugeAtStartState::Pending);
}

// uses-cert: stamp GOLD D469-20FD-7384-71E8
TEST(GaugeAtStart, BecomesNeverSeenOnlyAfterTheWindow)
{
    GaugeAtStart latch;
    latch.observe(GaugePresence::Absent, kJustBeforeTheEnd);
    EXPECT_EQ(latch.state(), GaugeAtStartState::Pending);
    latch.observe(GaugePresence::Absent, kWindowEnd);
    EXPECT_EQ(latch.state(), GaugeAtStartState::NeverSeen);
}

// uses-cert: stamp GOLD 5775-D5F5-B02D-9EE3
TEST(GaugeAtStart, AnUnreadGaugeIsNoAnswer)
{
    GaugeAtStart latch;
    latch.observe(GaugePresence::Unknown, kWindowEnd);
    EXPECT_EQ(latch.state(), GaugeAtStartState::NeverSeen);
}

// uses-cert: stamp GOLD 3AED-EF6B-F3A6-4264
TEST(GaugeAtStart, StaysSeenAfterALaterAbsence)
{
    GaugeAtStart latch;
    latch.observe(GaugePresence::Present, kBoot);
    latch.observe(GaugePresence::Absent, kWindowEnd);
    latch.observe(GaugePresence::Absent, kWellAfter);
    EXPECT_EQ(latch.state(), GaugeAtStartState::Seen);
}

// uses-cert: stamp GOLD 3314-779D-7465-53E3
TEST(GaugeAtStart, RisesToSeenWhenTheGaugeAnswersLater)
{
    GaugeAtStart latch;
    latch.observe(GaugePresence::Absent, kWindowEnd);
    latch.observe(GaugePresence::Present, kWellAfter);
    EXPECT_EQ(latch.state(), GaugeAtStartState::Seen);
}

}  // namespace
