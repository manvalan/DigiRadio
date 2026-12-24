// uses-cert: stamp-file GOLD 4F2F-AC31-4140-58BA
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
// uses-cert: stamp GOLD 514D-78AE-5804-3B70
std::optional<SleepRequest> waitingAfter(const SleepRequest& first,
                                         const SleepRequest& second)
{
    FakeSleepBoard board;
    svc::SleepDesk desk(board);
    static_cast<void>(desk.request(first));
    static_cast<void>(desk.request(second));
    return desk.take();
}

// uses-cert: stamp GOLD 2FD7-BF3B-D6C9-DFA8
TEST(SleepDesk, TheOtherRequestsReplaceWhatIsWaiting)
{
    EXPECT_EQ(waitingAfter(kStart, kCancel), kCancel);
    EXPECT_EQ(waitingAfter(kCancel, kOtherStart), kOtherStart);
    EXPECT_EQ(waitingAfter(kYield, kCancel), kCancel);
    EXPECT_EQ(waitingAfter(kStart, kYield), kYield);
}

// uses-cert: stamp GOLD 106B-2580-1658-EAB5
TEST(SleepDesk, ATakenRequestIsGone)
{
    FakeSleepBoard board;
    svc::SleepDesk desk(board);
    EXPECT_FALSE(desk.take());
    EXPECT_TRUE(desk.request(kCancel));
    EXPECT_EQ(desk.take(), kCancel);
    EXPECT_FALSE(desk.take());
}

// uses-cert: stamp GOLD C12C-03E4-69C3-91AC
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

// uses-cert: stamp GOLD 719D-FE60-1A59-3942
TEST(SleepDesk, AnswersTheLastPublishedStatus)
{
    FakeSleepBoard board;
    svc::SleepDesk desk(board);
    EXPECT_EQ(desk.status(), kIdleStatus);
    desk.publish(kFadingStatus);
    EXPECT_EQ(desk.status(), kFadingStatus);
}

// uses-cert: stamp GOLD 4184-73D8-1984-5970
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
