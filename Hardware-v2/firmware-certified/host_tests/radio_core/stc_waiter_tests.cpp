// uses-cert: stamp-file GOLD 0494-E094-C224-83B1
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
// uses-cert: stamp GOLD BDF6-C711-3DD8-E0F0
TEST(StcWaiter, LimitsAreDocumented)
{
    EXPECT_EQ(radio::kFmStcTimeout.value(), radio_test::kExpectedFmStcMs);
    EXPECT_EQ(radio::kDabStcTimeout.value(), radio_test::kExpectedDabStcMs);
}

/// It polls until STCINT is set.
// uses-cert: stamp GOLD 0A34-0CCE-58C5-FD21
TEST(StcWaiter, ReturnsOnceStcIsSet)
{
    Rig rig;
    rig.spi.addReply(radio_test::kStcPending, radio_test::kPendingPolls);
    rig.spi.addReply(radio_test::kStcDone);
    EXPECT_TRUE(rig.stc.wait(radio::kFmStcTimeout).has_value());
    EXPECT_EQ(rig.spi.transfers().size(), radio_test::kPendingPolls + 1);
}

/// No poll starts after the limit.
// uses-cert: stamp GOLD 9C30-0547-711F-8F22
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
// uses-cert: stamp GOLD 0180-FB31-A59A-D06F
TEST(StcWaiter, MuteChipIsNotADoneTune)
{
    Rig rig;
    rig.spi.addReply(radio_test::kSilent);
    const auto result = rig.stc.wait(radio::kFmStcTimeout);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::ChipMute);
}

/// A failed transfer ends the wait.
// uses-cert: stamp GOLD EDE4-BDCC-55DF-2E58
TEST(StcWaiter, BrokenBusIsBusError)
{
    Rig rig;
    rig.spi.breakBus();
    const auto result = rig.stc.wait(radio::kFmStcTimeout);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Bus);
}
