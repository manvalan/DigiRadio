// uses-cert: stamp-file GOLD 003C-A003-D78E-EC06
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
// uses-cert: stamp GOLD 4BC0-4817-38B0-4548
struct Rig {
    radio_test::FakeRadioTime time;
    radio_test::FakeRadioSpi spi{time};
    radio::CtsWaiter waiter{spi, time, time, nullptr};
};

/// The same waiter with the INTB line wired.
// uses-cert: stamp GOLD EE49-C7F7-E73E-1789
struct IntbRig {
    radio_test::FakeRadioTime time;
    radio_test::FakeRadioSpi spi{time};
    platform_test::FakeGpioPin intb;
    radio::CtsWaiter waiter{spi, time, time, &intb};
};

}  // namespace

/// A chip ready at once costs one read of lead-in and status, all zeros out.
// uses-cert: stamp GOLD 1C02-47B1-D41A-7CAA
TEST(CtsWaiter, ReadyAtFirstPoll)
{
    Rig rig;
    rig.spi.addReply(radio_test::kReadyReply);
    EXPECT_TRUE(rig.waiter.wait(radio::kCtsTimeout).has_value());
    ASSERT_EQ(rig.spi.transfers().size(), 1);
    EXPECT_TRUE(std::ranges::equal(rig.spi.transfers()[0].out,
                                   radio_test::kPollBytes));
    EXPECT_EQ(rig.spi.transfers()[0].wanted, radio_test::kPollLength);
}

/// A busy chip is polled once per period until it is ready.
// uses-cert: stamp GOLD EE9B-E639-1221-D54F
TEST(CtsWaiter, ReadyAfterSomePolls)
{
    Rig rig;
    rig.spi.addReply(radio_test::kBusyReply, radio_test::kBusyPolls);
    rig.spi.addReply(radio_test::kReadyReply);
    EXPECT_TRUE(rig.waiter.wait(radio::kCtsTimeout).has_value());
    EXPECT_EQ(rig.spi.transfers().size(), radio_test::kBusyPolls + 1);
    EXPECT_EQ(rig.time.nowMs(),
              radio_test::kBusyPolls * radio::kCtsPollPeriod.value());
}

/// The last poll falls on the limit and none after it.
// uses-cert: stamp GOLD E62D-33B8-BB75-224C
TEST(CtsWaiter, TimeoutIsExact)
{
    Rig rig;
    rig.spi.addReply(radio_test::kBusyReply);
    const auto result = rig.waiter.wait(core::Delay<core::ms>{
        radio_test::kOddTimeoutMs});
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Timeout);
    EXPECT_EQ(rig.spi.transfers().back().atMs, radio_test::kOddTimeoutMs);
    EXPECT_EQ(rig.spi.transfers().size(), radio_test::kOddTimeoutPolls);
    EXPECT_EQ(rig.time.nowMs(), radio_test::kOddTimeoutMs);
}

/// A wait that overruns the limit is not followed by a poll.
// uses-cert: stamp GOLD B485-36D2-FFE1-5132
TEST(CtsWaiter, NoPollAfterALateWakeUp)
{
    Rig rig;
    rig.spi.addReply(radio_test::kBusyReply);
    rig.time.oversleepBy(radio_test::kOddTimeoutMs);
    const auto result = rig.waiter.wait(core::Delay<core::ms>{
        radio_test::kOddTimeoutMs});
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Timeout);
    EXPECT_EQ(rig.spi.transfers().size(), 1);
}

/// The default limits are the ones of the task.
// uses-cert: stamp GOLD A161-8259-8722-4A8F
TEST(CtsWaiter, DefaultLimits)
{
    EXPECT_EQ(radio::kCtsTimeout.value(), radio_test::kExpectedCtsTimeoutMs);
    EXPECT_EQ(radio::kBootTimeout.value(), radio_test::kExpectedBootTimeoutMs);
}

/// Three mute reads in a row give ChipMute, long before the timeout.
// uses-cert: stamp GOLD 5A8A-9A7C-9184-5FAB
TEST(CtsWaiter, MuteChipFailsAfterThreeReads)
{
    Rig rig;
    rig.spi.addReply(radio_test::kMuteReply);
    const auto result = rig.waiter.wait(radio::kCtsTimeout);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::ChipMute);
    EXPECT_EQ(rig.spi.transfers().size(), radio_test::kExpectedMuteReads);
}

/// A real status between mute reads starts the count again.
// uses-cert: stamp GOLD 25DC-A56F-D4A1-7DC7
TEST(CtsWaiter, InterruptedMuteReadsDoNotAddUp)
{
    Rig rig;
    rig.spi.addReply(radio_test::kMuteReply, 2);
    rig.spi.addReply(radio_test::kBusyReply);
    rig.spi.addReply(radio_test::kMuteReply, 2);
    rig.spi.addReply(radio_test::kReadyReply);
    EXPECT_TRUE(rig.waiter.wait(radio::kCtsTimeout).has_value());
}

/// CTS with ERR_CMD ends the wait with CommandRejected.
// uses-cert: stamp GOLD FFD6-32D1-CC08-B073
TEST(CtsWaiter, ErrCmdIsRejected)
{
    Rig rig;
    rig.spi.addReply(radio_test::kRejectedReply);
    const auto result = rig.waiter.wait(radio::kCtsTimeout);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::CommandRejected);
    EXPECT_EQ(rig.spi.transfers().size(), 1);
}

/// A failed transfer ends the wait at once.
// uses-cert: stamp GOLD FF3A-D759-31C0-7DC6
TEST(CtsWaiter, BrokenBusIsBusError)
{
    Rig rig;
    rig.spi.breakBus();
    const auto result = rig.waiter.wait(radio::kCtsTimeout);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Bus);
    EXPECT_EQ(rig.spi.transfers().size(), 1);
}

/// INTB low makes the next poll immediate, every other time.
// uses-cert: stamp GOLD D449-99D1-3160-964B
TEST(CtsWaiter, IntbLowShortensTheWait)
{
    IntbRig rig;
    rig.intb.setInputLevel(radio_test::kIntbLow);
    rig.spi.addReply(radio_test::kBusyReply, radio_test::kBusyPolls);
    rig.spi.addReply(radio_test::kReadyReply);
    EXPECT_TRUE(rig.waiter.wait(radio::kCtsTimeout).has_value());
    EXPECT_EQ(rig.time.nowMs(), radio::kCtsPollPeriod.value());
}

/// INTB high keeps the normal period.
// uses-cert: stamp GOLD 95C4-6414-8103-A3F9
TEST(CtsWaiter, IntbHighKeepsThePeriod)
{
    IntbRig rig;
    rig.intb.setInputLevel(radio_test::kIntbHigh);
    rig.spi.addReply(radio_test::kBusyReply, radio_test::kBusyPolls);
    rig.spi.addReply(radio_test::kReadyReply);
    EXPECT_TRUE(rig.waiter.wait(radio::kCtsTimeout).has_value());
    EXPECT_EQ(rig.time.nowMs(),
              radio_test::kBusyPolls * radio::kCtsPollPeriod.value());
}

/// A line stuck low cannot spin the loop: the limit still ends the wait.
// uses-cert: stamp GOLD 7549-52FF-776E-EC7A
TEST(CtsWaiter, IntbStuckLowStillTimesOut)
{
    IntbRig rig;
    rig.intb.setInputLevel(radio_test::kIntbLow);
    rig.spi.addReply(radio_test::kBusyReply);
    const auto result = rig.waiter.wait(core::Delay<core::ms>{
        radio_test::kOddTimeoutMs});
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Timeout);
    EXPECT_EQ(rig.time.nowMs(), radio_test::kOddTimeoutMs);
}

/// INTB is only a hint: when it cannot be read the period applies.
// uses-cert: stamp GOLD EFA2-B780-63C6-2E1F
TEST(CtsWaiter, UnreadableIntbKeepsThePeriod)
{
    IntbRig rig;
    rig.intb.failNext(platform::PlatformError::Timeout);
    rig.spi.addReply(radio_test::kBusyReply);
    rig.spi.addReply(radio_test::kReadyReply);
    EXPECT_TRUE(rig.waiter.wait(radio::kCtsTimeout).has_value());
    EXPECT_EQ(rig.time.nowMs(), radio::kCtsPollPeriod.value());
}
