// uses-cert: stamp-file GOLD 224E-2694-ADBE-EA79
/// @file
/// Host tests of the transport of Si4684 commands over SPI.

#include <algorithm>
#include <array>

#include <gtest/gtest.h>

#include "store_test_values.hpp"
#include "fake_radio_spi.hpp"
#include "radio/si_transport.hpp"
#include "radio_test_constants.hpp"
#include "transport_test_constants.hpp"

namespace {

/// A transport without INTB over a fake chip and a fake clock.
// uses-cert: stamp GOLD 3DEF-ACEE-B8B3-6C19
struct Rig {
    radio_test::FakeRadioTime time;
    radio_test::FakeRadioSpi spi{time};
    radio::CtsWaiter waiter{spi, time, time, nullptr};
    radio::SiTransport transport{spi, waiter};
};

}  // namespace

/// The command bytes go out first, then the chip is polled until ready.
// uses-cert: stamp GOLD 51FB-F8FB-E45A-60A8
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
// uses-cert: stamp GOLD BAA7-5A30-C8D3-8BDC
TEST(SiTransport, SendUsesTheGivenTimeout)
{
    Rig rig;
    rig.spi.addReply(radio_test::kBusyReply);
    const auto result =
        rig.transport.send(radio::boot(),
                           core::Delay<core::ms>{radio_test::kOddTimeoutMs});
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Timeout);
    EXPECT_EQ(rig.time.nowMs(), radio_test::kOddTimeoutMs);
}

/// When the write fails nothing is polled.
// uses-cert: stamp GOLD 7834-2FA7-19AE-ACD9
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
// uses-cert: stamp GOLD E462-03CD-8CBA-C271
TEST(SiTransport, HostLoadIsOneTransfer)
{
    Rig rig;
    rig.spi.addReply(radio_test::kReadyReply);
    const auto header =
        radio::hostLoadHeader(
        radio_test::sizeOf(radio_test::kReadyPayload.size()));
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
// uses-cert: stamp GOLD 2B8C-65A7-8664-EDD4
TEST(SiTransport, HostLoadTakesTheLargestPayload)
{
    Rig rig;
    rig.spi.addReply(radio_test::kReadyReply);
    const auto header = radio::hostLoadHeader(
        radio_test::sizeOf(radio_test::kMaxPayload));
    ASSERT_TRUE(header.has_value());
    const radio_test::Bytes payload(radio_test::kMaxPayload, 1);
    EXPECT_TRUE(rig.transport.sendHostLoad(*header, payload).has_value());
    EXPECT_EQ(rig.spi.transfers()[0].out.size(),
              radio_test::kHostLoadHeaderBytes.size() + payload.size());
}

/// Too much or no payload is refused before the bus is used.
// uses-cert: stamp GOLD 0D6C-E473-D197-CCC5
TEST(SiTransport, HostLoadRefusesBadSizes)
{
    Rig rig;
    const auto header = radio::hostLoadHeader(
        radio_test::sizeOf(radio_test::kMaxPayload));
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
// uses-cert: stamp GOLD C32F-8722-1B77-C583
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
// uses-cert: stamp GOLD 920A-86B1-265F-37D2
TEST(SiTransport, HostLoadOnBrokenBusDoesNotPoll)
{
    Rig rig;
    rig.spi.breakBus();
    const auto header =
        radio::hostLoadHeader(
        radio_test::sizeOf(radio_test::kReadyPayload.size()));
    ASSERT_TRUE(header.has_value());
    const auto result =
        rig.transport.sendHostLoad(*header, radio_test::kReadyPayload);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Bus);
    EXPECT_EQ(rig.spi.transfers().size(), 1);
}

/// A reply is as long as the buffer and is parsed into status and payload.
// uses-cert: stamp GOLD A429-7C9E-C64C-F220
TEST(SiTransport, ReadReplyReadsTheBufferLength)
{
    Rig rig;
    rig.spi.addReply(radio_test::kReadyReply);
    std::array<std::uint8_t, radio_test::kReadyReply.size()> buffer{};
    const auto reply = rig.transport.readReply(buffer);
    ASSERT_TRUE(reply.has_value());
    EXPECT_TRUE(std::ranges::equal(reply->payload(),
                                   radio_test::kReadyPayload));
    EXPECT_EQ(rig.spi.transfers()[0].wanted, buffer.size());
}

/// Only zeros are clocked out, also after a host load used the same memory.
// uses-cert: stamp GOLD FCD5-6199-7422-DE91
TEST(SiTransport, ReadReplyClocksOutZeros)
{
    Rig rig;
    rig.spi.addReply(radio_test::kReadyReply);
    const auto header =
        radio::hostLoadHeader(
        radio_test::sizeOf(radio_test::kReadyPayload.size()));
    ASSERT_TRUE(header.has_value());
    ASSERT_TRUE(rig.transport
                    .sendHostLoad(*header, radio_test::kReadyPayload)
                    .has_value());
    std::array<std::uint8_t, radio_test::kReadyReply.size()> buffer{};
    ASSERT_TRUE(rig.transport.readReply(buffer).has_value());
    const auto& out = rig.spi.transfers().back().out;
    EXPECT_EQ(out, radio_test::Bytes(buffer.size(), 0));
}

/// A mute chip is reported by the read itself.
// uses-cert: stamp GOLD 1CB5-8B5B-C6D6-B8E6
TEST(SiTransport, ReadReplyDetectsAMuteChip)
{
    Rig rig;
    rig.spi.addReply(radio_test::kMuteReply);
    std::array<std::uint8_t, radio_test::kMuteReply.size()> buffer{};
    const auto reply = rig.transport.readReply(buffer);
    ASSERT_FALSE(reply.has_value());
    EXPECT_EQ(reply.error(), radio::RadioError::ChipMute);
}

/// A failed transfer is a bus error.
// uses-cert: stamp GOLD 313C-16A5-F99E-CFFC
TEST(SiTransport, ReadReplyOnBrokenBusIsBusError)
{
    Rig rig;
    rig.spi.breakBus();
    std::array<std::uint8_t, radio_test::kPollLength> buffer{};
    const auto reply = rig.transport.readReply(buffer);
    ASSERT_FALSE(reply.has_value());
    EXPECT_EQ(reply.error(), radio::RadioError::Bus);
}

/// A buffer larger than the transport memory is refused.
// uses-cert: stamp GOLD 5783-0AEA-A84C-E62C
TEST(SiTransport, ReadReplyRefusesAHugeBuffer)
{
    Rig rig;
    std::array<std::uint8_t, radio_test::kTooBigReply> buffer{};
    const auto reply = rig.transport.readReply(buffer);
    ASSERT_FALSE(reply.has_value());
    EXPECT_EQ(reply.error(), radio::RadioError::BadArgument);
    EXPECT_TRUE(rig.spi.transfers().empty());
}

/// A command built elsewhere goes out as it is, then the chip is polled.
// uses-cert: stamp GOLD 2FF4-61A5-DA89-D3DD
TEST(SiTransport, SendBytesWritesThenWaitsForCts)
{
    Rig rig;
    rig.spi.addReply(radio_test::kReadyReply);
    EXPECT_TRUE(
        rig.transport.sendBytes(radio_test::kLoadInitBytes).has_value());
    const auto& seen = rig.spi.transfers();
    ASSERT_EQ(seen.size(), 2);
    EXPECT_TRUE(std::ranges::equal(seen[0].out, radio_test::kLoadInitBytes));
}

/// No bytes and more than a transfer are refused before the bus is used.
// uses-cert: stamp GOLD FDBB-32F1-85C1-5C32
TEST(SiTransport, SendBytesRefusesBadSizes)
{
    Rig rig;
    const radio_test::Bytes tooBig(radio_test::kTooBigReply, 1);
    const auto empty = rig.transport.sendBytes({});
    const auto big = rig.transport.sendBytes(tooBig);
    ASSERT_FALSE(empty.has_value());
    ASSERT_FALSE(big.has_value());
    EXPECT_EQ(empty.error(), radio::RadioError::BadArgument);
    EXPECT_EQ(big.error(), radio::RadioError::BadArgument);
    EXPECT_TRUE(rig.spi.transfers().empty());
}
