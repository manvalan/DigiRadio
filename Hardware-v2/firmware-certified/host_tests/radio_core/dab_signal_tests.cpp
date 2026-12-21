// uses-cert: stamp-file GOLD 294E-7760-4843-AB85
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

// uses-cert: stamp GOLD FCFF-8D82-A3F7-E52C
TEST(DabSignal, readsTheLevelsAndTheFic)
{
    const auto signal = signalOf(radio_test::kDigradReply);
    EXPECT_EQ(signal.levels.rssi, radio_test::kRssi);
    EXPECT_EQ(signal.levels.snr, radio_test::kSnr);
    EXPECT_EQ(signal.levels.cnr, radio_test::kCnr);
    EXPECT_EQ(signal.fic.quality, radio_test::kFicQuality);
    EXPECT_EQ(signal.fic.errorCount, radio_test::kFibErrors);
    EXPECT_TRUE(signal.fic.errors);
}

// uses-cert: stamp GOLD BF72-E441-180F-C791
TEST(DabSignal, readsTheLock)
{
    const auto locked = signalOf(radio_test::kDigradReply);
    EXPECT_TRUE(locked.lock.acquired);
    EXPECT_TRUE(locked.lock.valid);
    EXPECT_EQ(locked.lock.tunedIndex, radio_test::kTunedIndex);
    const auto silent = signalOf(radio_test::kDigradNoSignalReply);
    EXPECT_FALSE(silent.lock.acquired);
    EXPECT_FALSE(silent.lock.valid);
    EXPECT_FALSE(silent.fic.errors);
}

}  // namespace
