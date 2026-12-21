// uses-cert: stamp-file GOLD E59C-EB3C-D3A4-010F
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

/// Header and payload leave in one transfer, followed by the CTS poll.
// uses-cert: stamp GOLD 9851-3BF9-FD4E-A27A
TEST(SiTransport, HostLoadIsOneTransfer)
{
    Rig rig;
    rig.spi.addReply(radio_test::kReadyReply);
    const auto header =
        radio::hostLoadHeader(radio_test::kReadyPayload.size());
    ASSERT_TRUE(header.has_value());
    EXPECT_TRUE(rig.transport
                    .sendHostLoad(*header, radio_test::kReadyPayload)
                    .has_value());
    const auto& seen = rig.spi.transfers();
    ASSERT_EQ(seen.size(), 2);
    EXPECT_TRUE(std::ranges::equal(seen[0].out,
                                   radio_test::kHostLoadTransfer));
}

/// The largest payload of the datasheet fits.
// uses-cert: stamp GOLD B8F4-5CAF-D5E2-B644
TEST(SiTransport, HostLoadTakesTheLargestPayload)
{
    Rig rig;
    rig.spi.addReply(radio_test::kReadyReply);
    const auto header = radio::hostLoadHeader(radio_test::kMaxPayload);
    ASSERT_TRUE(header.has_value());
    const radio_test::Bytes payload(radio_test::kMaxPayload, 1);
    EXPECT_TRUE(rig.transport.sendHostLoad(*header, payload).has_value());
    EXPECT_EQ(rig.spi.transfers()[0].out.size(),
              radio_test::kHostLoadHeaderBytes.size() + payload.size());
}

/// Too much or no payload is refused before the bus is used.
// uses-cert: stamp GOLD A656-F605-3622-0215
TEST(SiTransport, HostLoadRefusesBadSizes)
{
    Rig rig;
    const auto header = radio::hostLoadHeader(radio_test::kMaxPayload);
    ASSERT_TRUE(header.has_value());
    const radio_test::Bytes tooBig(radio_test::kTooBigPayload, 1);
    const auto big = rig.transport.sendHostLoad(*header, tooBig);
    const auto empty = rig.transport.sendHostLoad(*header, {});
    ASSERT_FALSE(big.has_value());
    ASSERT_FALSE(empty.has_value());
    EXPECT_EQ(big.error(), radio::RadioError::BadArgument);
    EXPECT_EQ(empty.error(), radio::RadioError::BadArgument);
    EXPECT_TRUE(rig.spi.transfers().empty());
}

/// Only a header of the host load size is accepted.
// uses-cert: stamp GOLD 3D02-F119-6C49-5D4B
TEST(SiTransport, HostLoadRefusesAnotherCommandAsHeader)
{
    Rig rig;
    const auto result =
        rig.transport.sendHostLoad(radio::boot(), radio_test::kReadyPayload);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::BadArgument);
    EXPECT_TRUE(rig.spi.transfers().empty());
}

/// A failed host load write is a bus error and is not polled.
// uses-cert: stamp GOLD D8EB-AFE6-32A4-44F6
TEST(SiTransport, HostLoadOnBrokenBusDoesNotPoll)
{
    Rig rig;
    rig.spi.breakBus();
    const auto header =
        radio::hostLoadHeader(radio_test::kReadyPayload.size());
    ASSERT_TRUE(header.has_value());
    const auto result =
        rig.transport.sendHostLoad(*header, radio_test::kReadyPayload);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Bus);
    EXPECT_EQ(rig.spi.transfers().size(), 1);
}
