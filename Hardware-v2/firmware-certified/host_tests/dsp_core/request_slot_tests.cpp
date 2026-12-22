// uses-cert: stamp-file GOLD 3D36-92B1-3CD5-E385
/// @file
/// One request handed from a waiting task to the serving task.

#include <gtest/gtest.h>

#include <atomic>
#include <thread>

#include "dsp/request_slot.hpp"
#include "meter_test_constants.hpp"

namespace {

using dsp::SlotError;
using namespace dsp::meter_test;

/// A small request and answer, so that the slot is tested on its own.
// uses-cert: stamp GOLD 6495-C917-B4BC-025D
struct Asked {
    std::int32_t value;
};

using Slot = dsp::RequestSlot<Asked, std::int32_t>;

/// Serves the slot until stopped, answering each request with its value.
// uses-cert: stamp GOLD A2EE-BB86-C470-A36D
void serve(Slot& slot, const std::atomic<bool>& stop)
{
    while (!stop) {
        if (const auto pending = slot.take()) {
            slot.answer(pending->ticket, pending->request.value);
        }
        std::this_thread::yield();
    }
}

// uses-cert: stamp GOLD 1D0F-6CC0-A1EA-9FE6
TEST(RequestSlotTest, NothingToTakeAtFirst)
{
    Slot slot;
    EXPECT_FALSE(slot.take());
}

// uses-cert: stamp GOLD 2011-1EEA-5F90-6F5F
TEST(RequestSlotTest, TheAnswerReachesTheOneThatAsked)
{
    Slot slot;
    const auto ticket = slot.post({kRounds});
    ASSERT_TRUE(ticket);
    const auto pending = slot.take();
    ASSERT_TRUE(pending);
    slot.answer(pending->ticket, pending->request.value);
    EXPECT_EQ(slot.await(*ticket, kShortWait), kRounds);
}

// uses-cert: stamp GOLD B5C5-7718-BCC7-0729
TEST(RequestSlotTest, BusyWhileOneRequestIsPending)
{
    Slot slot;
    ASSERT_TRUE(slot.post({1}));
    EXPECT_EQ(slot.post({2}).error(), SlotError::Busy);
    ASSERT_TRUE(slot.take());
    EXPECT_EQ(slot.post({2}).error(), SlotError::Busy);
}

// uses-cert: stamp GOLD EFB6-79E2-E52B-78D2
TEST(RequestSlotTest, ATimeoutFreesTheSlotAndDropsTheLateAnswer)
{
    Slot slot;
    const auto first = slot.post({1});
    ASSERT_TRUE(first);
    const auto taken = slot.take();
    EXPECT_EQ(slot.await(*first, kShortWait).error(), SlotError::Timeout);
    const auto second = slot.post({2});
    ASSERT_TRUE(second);
    slot.answer(taken->ticket, 1);
    EXPECT_EQ(slot.await(*second, kShortWait).error(), SlotError::Timeout);
}

// uses-cert: stamp GOLD 7458-36BD-75BF-7BD0
TEST(RequestSlotTest, ACancelledRequestIsNeverTaken)
{
    Slot slot;
    EXPECT_EQ(slot.submit({1}, kShortWait).error(), SlotError::Timeout);
    EXPECT_FALSE(slot.take());
}

// uses-cert: stamp GOLD 0F36-3979-7D6E-AC68
TEST(RequestSlotTest, TwoThreadsExchangeManyRequests)
{
    Slot slot;
    std::atomic<bool> stop{false};
    std::thread server(serve, std::ref(slot), std::cref(stop));
    for (std::int32_t round = 0; round < kRounds; ++round) {
        ASSERT_EQ(slot.submit({round}, kAnswerWait), round);
    }
    stop = true;
    server.join();
}

}  // namespace
