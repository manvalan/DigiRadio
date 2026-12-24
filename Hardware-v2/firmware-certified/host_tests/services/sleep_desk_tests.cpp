// uses-cert: stamp-file GOLD 361C-A0C5-284A-E659
/// @file
/// Tests of the mailbox between who asks for a sleep and who runs it.
#include <gtest/gtest.h>

#include <thread>

#include "sleep_fakes.hpp"
#include "svc/sleep_desk.hpp"

namespace {

using namespace svc_test;
using svc::SleepCancel;
using svc::SleepRequest;
using svc::SleepStart;
using svc::SleepYield;

const SleepRequest kStart{SleepStart{kTwoMinutes}};
const SleepRequest kOtherStart{SleepStart{kShortestSleep}};
const SleepRequest kCancel{SleepCancel{}};
const SleepRequest kYield{SleepYield{}};

/// What is waiting after the first request and then the second.
// uses-cert: stamp GOLD 6285-94FE-EF6A-0E34
std::optional<SleepRequest> waitingAfter(const SleepRequest& first,
                                         const SleepRequest& second)
{
    FakeSleepBoard board;
    svc::SleepDesk desk(board);
    static_cast<void>(desk.request(first));
    static_cast<void>(desk.request(second));
    return desk.take();
}

// uses-cert: stamp GOLD 7CE0-2DEF-8C09-175F
TEST(SleepDesk, TheOtherRequestsReplaceWhatIsWaiting)
{
    EXPECT_EQ(waitingAfter(kStart, kCancel), kCancel);
    EXPECT_EQ(waitingAfter(kCancel, kOtherStart), kOtherStart);
    EXPECT_EQ(waitingAfter(kYield, kCancel), kCancel);
    EXPECT_EQ(waitingAfter(kStart, kYield), kYield);
}

// uses-cert: stamp GOLD 2AC5-93FD-FEB4-A77E
TEST(SleepDesk, ATakenRequestIsGone)
{
    FakeSleepBoard board;
    svc::SleepDesk desk(board);
    EXPECT_FALSE(desk.take());
    EXPECT_TRUE(desk.request(kCancel));
    EXPECT_EQ(desk.take(), kCancel);
    EXPECT_FALSE(desk.take());
}

// uses-cert: stamp GOLD D218-C6A4-2318-3D36
TEST(SleepDesk, RefusesOnlyAStartWithTheAnalogSupplyOff)
{
    FakeSleepBoard board;
    board.state().analogOn = false;
    svc::SleepDesk desk(board);
    EXPECT_EQ(desk.request(kStart).error(),
              svc::SleepRequestError::AnalogOff);
    EXPECT_FALSE(desk.take());
    EXPECT_TRUE(desk.request(kCancel));
    EXPECT_TRUE(desk.request(kYield));
}

// uses-cert: stamp GOLD 8B80-73E7-413F-F110
TEST(SleepDesk, AnswersTheLastPublishedStatus)
{
    FakeSleepBoard board;
    svc::SleepDesk desk(board);
    EXPECT_EQ(desk.status(), kIdleStatus);
    desk.publish(kFadingStatus);
    EXPECT_EQ(desk.status(), kFadingStatus);
}

// uses-cert: stamp GOLD 3DE4-EA39-D604-4F5C
TEST(SleepDesk, PassesRequestsAndStatusBetweenTasks)
{
    FakeSleepBoard board;
    svc::SleepDesk desk(board);
    std::thread asker([&desk] {
        for (std::size_t turn = 0; turn < kManyRequests; ++turn) {
            static_cast<void>(desk.request(kStart));
            static_cast<void>(desk.status());
        }
    });
    for (std::size_t turn = 0; turn < kManyRequests; ++turn) {
        static_cast<void>(desk.take());
        desk.publish(kFadingStatus);
    }
    asker.join();
    EXPECT_EQ(desk.status(), kFadingStatus);
}

}  // namespace
