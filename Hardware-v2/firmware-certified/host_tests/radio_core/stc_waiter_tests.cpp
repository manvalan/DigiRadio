// uses-cert: stamp-file GOLD A9C3-8227-549D-5523
/// @file
/// Host tests of the wait for the tune-complete flag.

#include <gtest/gtest.h>

#include "fake_radio_spi.hpp"
#include "radio/stc_waiter.hpp"
#include "radio/tuner_constants.hpp"
#include "tuner_test_constants.hpp"

namespace {

/// A waiter over a fake chip and a fake clock.
// uses-cert: stamp GOLD E1CD-E0B4-E453-B0D6
struct Rig {
    radio_test::FakeRadioTime time;
    radio_test::FakeRadioSpi spi{time};
    radio::CtsWaiter cts{spi, time, time, nullptr};
    radio::SiTransport transport{spi, cts};
    radio::StcWaiter stc{transport, time, time};
};

}  // namespace

/// The limits are the ones of the card and of the legacy driver.
// uses-cert: stamp GOLD C561-A635-739C-0A42
TEST(StcWaiter, LimitsAreDocumented)
{
    EXPECT_EQ(radio::kFmStcTimeoutMs, radio_test::kExpectedFmStcMs);
    EXPECT_EQ(radio::kDabStcTimeoutMs, radio_test::kExpectedDabStcMs);
}

/// It polls until STCINT is set.
// uses-cert: stamp GOLD D72E-A046-BB4D-9ABF
TEST(StcWaiter, ReturnsOnceStcIsSet)
{
    Rig rig;
    rig.spi.addReply(radio_test::kStcPending, radio_test::kPendingPolls);
    rig.spi.addReply(radio_test::kStcDone);
    EXPECT_TRUE(rig.stc.wait(radio::kFmStcTimeoutMs).has_value());
    EXPECT_EQ(rig.spi.transfers().size(), radio_test::kPendingPolls + 1);
}

/// No poll starts after the limit.
// uses-cert: stamp GOLD A3BE-1F6A-AFE8-D0F0
TEST(StcWaiter, NeverSetIsTimeout)
{
    Rig rig;
    rig.spi.addReply(radio_test::kStcPending);
    const auto result = rig.stc.wait(radio_test::kShortStcMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Timeout);
    EXPECT_EQ(rig.spi.transfers().size(), radio_test::kShortStcPolls);
    EXPECT_EQ(rig.time.nowMs(), radio_test::kShortStcMs);
}

/// All ones has the STC bit set but is never a success.
// uses-cert: stamp GOLD 0FC1-189F-45E1-F16A
TEST(StcWaiter, MuteChipIsNotADoneTune)
{
    Rig rig;
    rig.spi.addReply(radio_test::kSilent);
    const auto result = rig.stc.wait(radio::kFmStcTimeoutMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::ChipMute);
}

/// A failed transfer ends the wait.
// uses-cert: stamp GOLD 0B7B-C337-7B08-B538
TEST(StcWaiter, BrokenBusIsBusError)
{
    Rig rig;
    rig.spi.breakBus();
    const auto result = rig.stc.wait(radio::kFmStcTimeoutMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Bus);
}
