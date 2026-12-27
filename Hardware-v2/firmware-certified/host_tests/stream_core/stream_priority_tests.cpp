// uses-cert: stamp-file GOLD D14B-0656-0FFE-3FB3
/// @file
/// The web radio lets go within three seconds and comes back after the phone.

#include <gtest/gtest.h>

#include "stream/stream_priority.hpp"
#include "stream_test_constants.hpp"

namespace {

using stream::PriorityVerdict;
using stream::StreamPriority;
using namespace stream_test;

// uses-cert: stamp GOLD 3649-236C-2D7D-C92F
TEST(StreamPriority, LetsTheWebRadioPlayWithoutAPhone)
{
    EXPECT_EQ(StreamPriority().verdict(kOpened),
              PriorityVerdict::WebRadioFree);
}

// uses-cert: stamp GOLD 46A1-9C77-50D8-F29A
PriorityVerdict waitingAfter(core::Delay<core::ms> elapsed)
{
    StreamPriority priority;
    priority.phoneStarted(kOpened);
    return priority.verdict(kOpened + elapsed);
}

// uses-cert: stamp GOLD 8CBE-CFE1-9BBF-D6F8
TEST(StreamPriority, AsksTheWebRadioToStopWithinThreeSeconds)
{
    EXPECT_EQ(waitingAfter(kNoTime), PriorityVerdict::WebRadioMustYield);
    EXPECT_EQ(waitingAfter(kYieldTime - kOneMs),
              PriorityVerdict::WebRadioMustYield);
    EXPECT_EQ(waitingAfter(kYieldTime), PriorityVerdict::WebRadioOverdue);
    EXPECT_EQ(waitingAfter(kYieldTime + kOneMs),
              PriorityVerdict::WebRadioOverdue);
}

// uses-cert: stamp GOLD 9F16-A635-BCFF-40E8
TEST(StreamPriority, ASecondStartDoesNotRestartTheThreeSeconds)
{
    StreamPriority priority;
    priority.phoneStarted(kOpened);
    priority.phoneStarted(kOpened + kYieldTime);
    EXPECT_EQ(priority.verdict(kOpened + kYieldTime),
              PriorityVerdict::WebRadioOverdue);
}

// uses-cert: stamp GOLD E191-E99A-A2FB-870F
TEST(StreamPriority, KeepsTheWebRadioOutUntilThePhoneEnds)
{
    StreamPriority priority;
    priority.phoneStarted(kOpened);
    priority.webRadioYielded();
    EXPECT_EQ(priority.verdict(kOpened + kLongAfter),
              PriorityVerdict::WebRadioYielded);
    priority.phoneEnded();
    EXPECT_EQ(priority.verdict(kOpened + kLongAfter),
              PriorityVerdict::WebRadioFree);
}

// uses-cert: stamp GOLD 9CE6-4DE7-FC91-41F6
TEST(StreamPriority, ForgetsAYieldOfTheSessionBefore)
{
    StreamPriority priority;
    priority.webRadioYielded();
    priority.phoneStarted(kOpened);
    EXPECT_EQ(priority.verdict(kOpened),
              PriorityVerdict::WebRadioMustYield);
    priority.webRadioYielded();
    priority.phoneEnded();
    priority.phoneStarted(kOpened);
    EXPECT_EQ(priority.verdict(kOpened),
              PriorityVerdict::WebRadioMustYield);
}

}  // namespace
