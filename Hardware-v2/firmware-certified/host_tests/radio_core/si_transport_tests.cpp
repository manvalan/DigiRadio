// uses-cert: stamp-file GOLD 1DA8-C240-E4A1-491B
/// @file
/// Host tests of the transport of Si4684 commands over SPI.

#include <algorithm>

#include <gtest/gtest.h>

#include "fake_radio_spi.hpp"
#include "radio/si_transport.hpp"
#include "radio_test_constants.hpp"
#include "transport_test_constants.hpp"

namespace {

/// A transport without INTB over a fake chip and a fake clock.
// uses-cert: stamp GOLD 49B9-F291-C1D6-91F3
struct Rig {
    radio_test::FakeRadioTime time;
    radio_test::FakeRadioSpi spi{time};
    radio::CtsWaiter waiter{spi, time, time, nullptr};
    radio::SiTransport transport{spi, waiter};
};

}  // namespace

/// The command bytes go out first, then the chip is polled until ready.
// uses-cert: stamp GOLD 4CF2-BE0F-032F-33E5
TEST(SiTransport, SendWritesThenWaitsForCts)
{
    Rig rig;
    rig.spi.addReply(radio_test::kBusyReply);
    rig.spi.addReply(radio_test::kReadyReply);
    EXPECT_TRUE(rig.transport.send(radio::loadInit()).has_value());
    const auto& seen = rig.spi.transfers();
    ASSERT_EQ(seen.size(), radio_test::kSendTransfers);
    EXPECT_TRUE(std::ranges::equal(seen[0].out, radio_test::kLoadInitBytes));
    EXPECT_EQ(seen[0].wanted, 0);
    EXPECT_EQ(seen[1].wanted, radio_test::kPollLength);
}

/// A long wait is passed explicitly and replaces the default.
// uses-cert: stamp GOLD CB12-B27E-DD65-9CB2
TEST(SiTransport, SendUsesTheGivenTimeout)
{
    Rig rig;
    rig.spi.addReply(radio_test::kBusyReply);
    const auto result =
        rig.transport.send(radio::boot(), radio_test::kOddTimeoutMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Timeout);
    EXPECT_EQ(rig.time.nowMs(), radio_test::kOddTimeoutMs);
}

/// When the write fails nothing is polled.
// uses-cert: stamp GOLD 8A6C-00D5-6F88-61ED
TEST(SiTransport, SendOnBrokenBusDoesNotPoll)
{
    Rig rig;
    rig.spi.breakBus();
    const auto result = rig.transport.send(radio::boot());
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Bus);
    EXPECT_EQ(rig.spi.transfers().size(), 1);
}
