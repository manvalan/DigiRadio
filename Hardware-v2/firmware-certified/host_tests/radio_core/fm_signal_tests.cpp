// uses-cert: stamp-file GOLD C0F6-8066-BB86-33A4
/// @file
/// Host tests of the reading of the FM signal quality.

#include <cstdint>
#include <span>

#include <gtest/gtest.h>

#include "fm_test_values.hpp"
#include "fm_test_constants.hpp"
#include "radio/fm_signal.hpp"

namespace {

/// FM_RSQ_STATUS reading of the raw bytes of one reply.
// uses-cert: stamp GOLD 4410-FDC5-020D-F415
radio::RadioResult<radio::FmSignal> read(std::span<const std::uint8_t> raw)
{
    const auto reply = radio::SiReply::parse(raw);
    if (!reply) {
        return std::unexpected(reply.error());
    }
    return radio::parseFmRsq(*reply);
}

}  // namespace

/// RSSI, SNR and the frequency offset keep their sign.
// uses-cert: stamp GOLD EAE9-E98F-2533-6075
TEST(FmSignal, ReadsSignedFields)
{
    const auto signal = read(radio_test::kRsqReply);
    ASSERT_TRUE(signal.has_value());
    EXPECT_EQ(signal->rssi.dbuv, radio_test::kRsqRssi);
    EXPECT_EQ(signal->snr.value(), radio_test::kRsqSnr);
    EXPECT_EQ(signal->freqOffset.value(), radio_test::kRsqOffsetPpm);
    EXPECT_EQ(signal->multipath, radio_test::kRsqMultipath);
    EXPECT_EQ(signal->frequency,
              radio_test::kiloHertz(radio_test::kMidKhz));
    EXPECT_EQ(signal->validity, radio::SignalValidity::Valid);
    EXPECT_FALSE(signal->afcRail);
}

/// The AFC rail flag is separate from valid; multipath may be absent.
// uses-cert: stamp GOLD 615A-19BE-FF7D-3235
TEST(FmSignal, ReadsFlagsWithoutMultipath)
{
    const auto signal = read(radio_test::kRsqRailReply);
    ASSERT_TRUE(signal.has_value());
    EXPECT_EQ(signal->validity, radio::SignalValidity::Invalid);
    EXPECT_TRUE(signal->afcRail);
    EXPECT_FALSE(signal->multipath.has_value());
    EXPECT_EQ(signal->rssi.dbuv, radio_test::kRailRssi);
    EXPECT_EQ(signal->snr.value(), radio_test::kRailSnr);
    EXPECT_EQ(signal->freqOffset.value(), radio_test::kRailOffsetPpm);
    EXPECT_EQ(signal->frequency,
              radio_test::kiloHertz(radio_test::kLowKhz));
}

/// A reply that ends before SNR is refused.
// uses-cert: stamp GOLD B086-6316-2789-0790
TEST(FmSignal, ShortReplyIsBad)
{
    const auto signal = read(radio_test::kRsqShortReply);
    ASSERT_FALSE(signal.has_value());
    EXPECT_EQ(signal.error(), radio::RadioError::BadReply);
}

/// Bytes read before CTS are not a measurement.
// uses-cert: stamp GOLD F469-9084-7A7D-22AB
TEST(FmSignal, BusyReplyIsNotReady)
{
    const auto signal = read(radio_test::kRsqBusyReply);
    ASSERT_FALSE(signal.has_value());
    EXPECT_EQ(signal.error(), radio::RadioError::NotReady);
}

/// STCINT is bit 0 of STATUS0.
// uses-cert: stamp GOLD 87EF-07F1-DFE3-6445
TEST(FmSignal, StcReachedFollowsStatus0)
{
    const auto done = radio::SiReply::parse(radio_test::kRsqReply);
    const auto pending = radio::SiReply::parse(radio_test::kRsqRailReply);
    ASSERT_TRUE(done.has_value());
    ASSERT_TRUE(pending.has_value());
    EXPECT_TRUE(radio::stcReached(*done));
    EXPECT_FALSE(radio::stcReached(*pending));
}
