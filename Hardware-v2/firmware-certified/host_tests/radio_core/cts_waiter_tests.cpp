// uses-cert: stamp-file GOLD EBC5-A797-04B2-624A
/// @file
/// Host tests of the wait for the clear-to-send flag of the Si4684.

#include <algorithm>

#include <gtest/gtest.h>

#include "fake_gpio_pin.hpp"
#include "fake_radio_spi.hpp"
#include "radio/cts_waiter.hpp"
#include "radio_test_constants.hpp"
#include "transport_test_constants.hpp"

namespace {

/// A waiter without INTB over a fake chip and a fake clock.
// uses-cert: stamp GOLD 0D5F-A98C-5DE0-E1C0
struct Rig {
    radio_test::FakeRadioTime time;
    radio_test::FakeRadioSpi spi{time};
    radio::CtsWaiter waiter{spi, time, time, nullptr};
};

/// The same waiter with the INTB line wired.
// uses-cert: stamp GOLD 590B-D8F8-7D7D-3433
struct IntbRig {
    radio_test::FakeRadioTime time;
    radio_test::FakeRadioSpi spi{time};
    platform_test::FakeGpioPin intb;
    radio::CtsWaiter waiter{spi, time, time, &intb};
};

}  // namespace

/// A chip ready at once costs one read of lead-in and status, all zeros out.
// uses-cert: stamp GOLD 21BC-CFE9-B67D-3A6F
TEST(CtsWaiter, ReadyAtFirstPoll)
{
    Rig rig;
    rig.spi.addReply(radio_test::kReadyReply);
    EXPECT_TRUE(rig.waiter.wait(radio::kCtsTimeoutMs).has_value());
    ASSERT_EQ(rig.spi.transfers().size(), 1);
    EXPECT_TRUE(std::ranges::equal(rig.spi.transfers()[0].out,
                                   radio_test::kPollBytes));
    EXPECT_EQ(rig.spi.transfers()[0].wanted, radio_test::kPollLength);
}

/// A busy chip is polled once per period until it is ready.
// uses-cert: stamp GOLD D5CE-99DE-1E7C-9CE4
TEST(CtsWaiter, ReadyAfterSomePolls)
{
    Rig rig;
    rig.spi.addReply(radio_test::kBusyReply, radio_test::kBusyPolls);
    rig.spi.addReply(radio_test::kReadyReply);
    EXPECT_TRUE(rig.waiter.wait(radio::kCtsTimeoutMs).has_value());
    EXPECT_EQ(rig.spi.transfers().size(), radio_test::kBusyPolls + 1);
    EXPECT_EQ(rig.time.nowMs(),
              radio_test::kBusyPolls * radio::kCtsPollPeriodMs);
}

/// The last poll falls on the limit and none after it.
// uses-cert: stamp GOLD 0235-A1EB-203C-1F2E
TEST(CtsWaiter, TimeoutIsExact)
{
    Rig rig;
    rig.spi.addReply(radio_test::kBusyReply);
    const auto result = rig.waiter.wait(radio_test::kOddTimeoutMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Timeout);
    EXPECT_EQ(rig.spi.transfers().back().atMs, radio_test::kOddTimeoutMs);
    EXPECT_EQ(rig.spi.transfers().size(), radio_test::kOddTimeoutPolls);
    EXPECT_EQ(rig.time.nowMs(), radio_test::kOddTimeoutMs);
}

/// A wait that overruns the limit is not followed by a poll.
// uses-cert: stamp GOLD BF25-57DF-93C3-95E6
TEST(CtsWaiter, NoPollAfterALateWakeUp)
{
    Rig rig;
    rig.spi.addReply(radio_test::kBusyReply);
    rig.time.oversleepBy(radio_test::kOddTimeoutMs);
    const auto result = rig.waiter.wait(radio_test::kOddTimeoutMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Timeout);
    EXPECT_EQ(rig.spi.transfers().size(), 1);
}

/// The default limits are the ones of the task.
// uses-cert: stamp GOLD CF93-EDAF-B191-E135
TEST(CtsWaiter, DefaultLimits)
{
    EXPECT_EQ(radio::kCtsTimeoutMs, radio_test::kExpectedCtsTimeoutMs);
    EXPECT_EQ(radio::kBootTimeoutMs, radio_test::kExpectedBootTimeoutMs);
}

/// Three mute reads in a row give ChipMute, long before the timeout.
// uses-cert: stamp GOLD 1837-78E7-FACF-BB39
TEST(CtsWaiter, MuteChipFailsAfterThreeReads)
{
    Rig rig;
    rig.spi.addReply(radio_test::kMuteReply);
    const auto result = rig.waiter.wait(radio::kCtsTimeoutMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::ChipMute);
    EXPECT_EQ(rig.spi.transfers().size(), radio_test::kExpectedMuteReads);
}

/// A real status between mute reads starts the count again.
// uses-cert: stamp GOLD 04B1-B325-862B-CB0F
TEST(CtsWaiter, InterruptedMuteReadsDoNotAddUp)
{
    Rig rig;
    rig.spi.addReply(radio_test::kMuteReply, 2);
    rig.spi.addReply(radio_test::kBusyReply);
    rig.spi.addReply(radio_test::kMuteReply, 2);
    rig.spi.addReply(radio_test::kReadyReply);
    EXPECT_TRUE(rig.waiter.wait(radio::kCtsTimeoutMs).has_value());
}

/// CTS with ERR_CMD ends the wait with CommandRejected.
// uses-cert: stamp GOLD 9C54-B036-6E01-D27F
TEST(CtsWaiter, ErrCmdIsRejected)
{
    Rig rig;
    rig.spi.addReply(radio_test::kRejectedReply);
    const auto result = rig.waiter.wait(radio::kCtsTimeoutMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::CommandRejected);
    EXPECT_EQ(rig.spi.transfers().size(), 1);
}

/// A failed transfer ends the wait at once.
// uses-cert: stamp GOLD 2100-8456-FB77-7479
TEST(CtsWaiter, BrokenBusIsBusError)
{
    Rig rig;
    rig.spi.breakBus();
    const auto result = rig.waiter.wait(radio::kCtsTimeoutMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Bus);
    EXPECT_EQ(rig.spi.transfers().size(), 1);
}

/// INTB low makes the next poll immediate, every other time.
// uses-cert: stamp GOLD 7891-6A4B-5AB5-2A81
TEST(CtsWaiter, IntbLowShortensTheWait)
{
    IntbRig rig;
    rig.intb.setInputLevel(radio_test::kIntbLow);
    rig.spi.addReply(radio_test::kBusyReply, radio_test::kBusyPolls);
    rig.spi.addReply(radio_test::kReadyReply);
    EXPECT_TRUE(rig.waiter.wait(radio::kCtsTimeoutMs).has_value());
    EXPECT_EQ(rig.time.nowMs(), radio::kCtsPollPeriodMs);
}

/// INTB high keeps the normal period.
// uses-cert: stamp GOLD CF49-25EB-4912-B3D4
TEST(CtsWaiter, IntbHighKeepsThePeriod)
{
    IntbRig rig;
    rig.intb.setInputLevel(radio_test::kIntbHigh);
    rig.spi.addReply(radio_test::kBusyReply, radio_test::kBusyPolls);
    rig.spi.addReply(radio_test::kReadyReply);
    EXPECT_TRUE(rig.waiter.wait(radio::kCtsTimeoutMs).has_value());
    EXPECT_EQ(rig.time.nowMs(),
              radio_test::kBusyPolls * radio::kCtsPollPeriodMs);
}

/// A line stuck low cannot spin the loop: the limit still ends the wait.
// uses-cert: stamp GOLD 4156-F1E8-6545-6AD6
TEST(CtsWaiter, IntbStuckLowStillTimesOut)
{
    IntbRig rig;
    rig.intb.setInputLevel(radio_test::kIntbLow);
    rig.spi.addReply(radio_test::kBusyReply);
    const auto result = rig.waiter.wait(radio_test::kOddTimeoutMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Timeout);
    EXPECT_EQ(rig.time.nowMs(), radio_test::kOddTimeoutMs);
}

/// INTB is only a hint: when it cannot be read the period applies.
// uses-cert: stamp GOLD 7E7B-4C5A-3C1D-0D87
TEST(CtsWaiter, UnreadableIntbKeepsThePeriod)
{
    IntbRig rig;
    rig.intb.failNext(platform::PlatformError::Timeout);
    rig.spi.addReply(radio_test::kBusyReply);
    rig.spi.addReply(radio_test::kReadyReply);
    EXPECT_TRUE(rig.waiter.wait(radio::kCtsTimeoutMs).has_value());
    EXPECT_EQ(rig.time.nowMs(), radio::kCtsPollPeriodMs);
}
