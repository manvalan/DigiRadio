// uses-cert: stamp-file GOLD 8AAF-2B16-A88A-7B86
/// @file
/// Host tests of the reading of DAB_DIGRAD_STATUS.

#include <gtest/gtest.h>

#include "dab_test_constants.hpp"
#include "radio/dab_signal.hpp"

namespace {

// uses-cert: stamp GOLD E5DF-A25A-238D-D243
TEST(DabSignal, refusesAShortReply)
{
    const auto reply = radio::SiReply::parse(radio_test::kShortDigradReply);
    ASSERT_TRUE(reply.has_value());
    const auto signal = radio::parseDigradStatus(*reply);
    ASSERT_FALSE(signal.has_value());
    EXPECT_EQ(signal.error(), radio::RadioError::BadReply);
}

// uses-cert: stamp GOLD DD96-8181-3694-3F8E
radio::DabSignal signalOf(std::span<const std::uint8_t> raw)
{
    return radio::parseDigradStatus(radio::SiReply::parse(raw).value())
        .value();
}

// uses-cert: stamp GOLD 8A92-480F-46AC-C8C4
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

// uses-cert: stamp GOLD DF66-4FCF-66E0-0358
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

/// FAST_DECT comes from RESP22; a reply that stops at TUNE_INDEX has none.
// uses-cert: stamp GOLD 9E2C-A51A-CF47-6535
TEST(DabSignal, readsFastDetectWhenThere)
{
    EXPECT_EQ(signalOf(radio_test::kFullDigradReply).lock.fastDetect,
              radio_test::kFastDetect);
    EXPECT_EQ(signalOf(radio_test::kDigradReply).lock.fastDetect,
              std::nullopt);
}
