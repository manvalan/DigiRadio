// uses-cert: stamp-file GOLD 5D97-D046-EFBC-DB9A
/// @file
/// Host tests of the wait for the tune-complete flag.

#include <gtest/gtest.h>

#include "fake_radio_spi.hpp"
#include "radio/stc_waiter.hpp"
#include "radio/tuner_constants.hpp"
#include "tuner_test_constants.hpp"

namespace {

/// A waiter over a fake chip and a fake clock.
// uses-cert: stamp GOLD 28AA-CFE9-DC29-86A0
struct Rig {
    radio_test::FakeRadioTime time;
    radio_test::FakeRadioSpi spi{time};
    radio::CtsWaiter cts{spi, time, time, nullptr};
    radio::SiTransport transport{spi, cts};
    radio::StcWaiter stc{transport, time, time};
};

}  // namespace

/// The limits are the ones of the card and of the legacy driver.
// uses-cert: stamp GOLD 0AA2-33CA-511A-8B85
TEST(StcWaiter, LimitsAreDocumented)
{
    EXPECT_EQ(radio::kFmStcTimeout.value(), radio_test::kExpectedFmStcMs);
    EXPECT_EQ(radio::kDabStcTimeout.value(), radio_test::kExpectedDabStcMs);
}

/// It polls until STCINT is set.
// uses-cert: stamp GOLD 3AD4-D040-3FF4-52CD
TEST(StcWaiter, ReturnsOnceStcIsSet)
{
    Rig rig;
    rig.spi.addReply(radio_test::kStcPending, radio_test::kPendingPolls);
    rig.spi.addReply(radio_test::kStcDone);
    EXPECT_TRUE(rig.stc.wait(radio::kFmStcTimeout).has_value());
    EXPECT_EQ(rig.spi.transfers().size(), radio_test::kPendingPolls + 1);
}

/// No poll starts after the limit.
// uses-cert: stamp GOLD 6D85-5135-AF8B-EBEB
TEST(StcWaiter, NeverSetIsTimeout)
{
    Rig rig;
    rig.spi.addReply(radio_test::kStcPending);
    const auto result = rig.stc.wait(
        core::Delay<core::ms>{radio_test::kShortStcMs});
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Timeout);
    EXPECT_EQ(rig.spi.transfers().size(), radio_test::kShortStcPolls);
    EXPECT_EQ(rig.time.nowMs(), radio_test::kShortStcMs);
}

/// All ones has the STC bit set but is never a success.
// uses-cert: stamp GOLD FF6D-0CA9-B9BD-1FE2
TEST(StcWaiter, MuteChipIsNotADoneTune)
{
    Rig rig;
    rig.spi.addReply(radio_test::kSilent);
    const auto result = rig.stc.wait(radio::kFmStcTimeout);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::ChipMute);
}

/// A failed transfer ends the wait.
// uses-cert: stamp GOLD EBEA-04AF-E35E-847C
TEST(StcWaiter, BrokenBusIsBusError)
{
    Rig rig;
    rig.spi.breakBus();
    const auto result = rig.stc.wait(radio::kFmStcTimeout);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Bus);
}
