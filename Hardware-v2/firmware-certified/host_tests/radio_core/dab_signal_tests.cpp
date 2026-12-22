// uses-cert: stamp-file GOLD C37A-9FE8-5A50-9DB6
/// @file
/// Host tests of the reading of DAB_DIGRAD_STATUS.

#include <gtest/gtest.h>

#include "dab_test_constants.hpp"
#include "radio/dab_signal.hpp"

namespace {

// uses-cert: stamp GOLD 2BB2-6794-EF09-CB03
TEST(DabSignal, refusesAShortReply)
{
    const auto reply = radio::SiReply::parse(radio_test::kShortDigradReply);
    ASSERT_TRUE(reply.has_value());
    const auto signal = radio::parseDigradStatus(*reply);
    ASSERT_FALSE(signal.has_value());
    EXPECT_EQ(signal.error(), radio::RadioError::BadReply);
}

// uses-cert: stamp GOLD 6910-48F8-66CC-9EF8
radio::DabSignal signalOf(std::span<const std::uint8_t> raw)
{
    return radio::parseDigradStatus(radio::SiReply::parse(raw).value())
        .value();
}

// uses-cert: stamp GOLD 8CA1-2C90-B99B-C835
TEST(DabSignal, readsTheLevelsAndTheFic)
{
    const auto signal = signalOf(radio_test::kDigradReply);
    EXPECT_EQ(signal.levels.rssi.dbuv, radio_test::kRssi);
    EXPECT_EQ(signal.levels.snr, radio_test::kSnr);
    EXPECT_EQ(signal.levels.cnr, radio_test::kCnr);
    EXPECT_EQ(signal.fic.quality, radio_test::kFicQuality);
    EXPECT_EQ(signal.fic.errorCount, radio_test::kFibErrors);
    EXPECT_TRUE(signal.fic.errors);
}

// uses-cert: stamp GOLD 1E2D-F4C8-8913-D3EB
TEST(DabSignal, readsTheLock)
{
    const auto locked = signalOf(radio_test::kDigradReply);
    EXPECT_EQ(locked.lock.acquisition,
              radio::Acquisition::Acquired);
    EXPECT_EQ(locked.lock.validity,
              radio::SignalValidity::Valid);
    EXPECT_EQ(locked.lock.tunedIndex, radio_test::kTunedIndex);
    const auto silent = signalOf(radio_test::kDigradNoSignalReply);
    EXPECT_EQ(silent.lock.acquisition,
              radio::Acquisition::Searching);
    EXPECT_EQ(silent.lock.validity,
              radio::SignalValidity::Invalid);
    EXPECT_FALSE(silent.fic.errors);
}

}  // namespace
