// uses-cert: stamp-file GOLD 66CE-765D-2999-477B
/// @file
/// Host tests of the count of the channels a scan job skips.

#include <gtest/gtest.h>

#include <cstddef>

#include "radio/fm_constants.hpp"
#include "radio/scan_constants.hpp"
#include "radio/scan_skips.hpp"

namespace {

using radio::ScanStep;

/// A refusal of the tune of the bottom of FM.
constexpr radio::ScanFault kFault{
    core::Frequency<core::kHz>{radio::kFmBandBottomKhz},
    radio::kOpFmTuneFreq, radio::RadioError::Timeout};

/// Refusals below the limit in a row are skipped; the limit ends the job.
// uses-cert: stamp GOLD B7BA-108C-47A0-0B93
TEST(ScanSkips, theLimitInARowEndsTheJob)
{
    radio::ScanSkips skips;
    for (std::size_t i = 1; i < radio::kScanFailuresInARow; ++i) {
        EXPECT_EQ(skips.noteRefusal(kFault), ScanStep::Continue);
    }
    EXPECT_EQ(skips.noteRefusal(kFault), ScanStep::Failed);
    EXPECT_EQ(skips.skipped(), radio::kScanFailuresInARow);
}

/// A channel read between refusals starts the row again.
// uses-cert: stamp GOLD C26F-4987-E687-3B24
TEST(ScanSkips, aReadChannelStartsTheRowAgain)
{
    radio::ScanSkips skips;
    for (std::size_t i = 1; i < radio::kScanFailuresInARow; ++i) {
        static_cast<void>(skips.noteRefusal(kFault));
    }
    skips.noteRead();
    EXPECT_EQ(skips.noteRefusal(kFault), ScanStep::Continue);
}

/// A job that skipped channels and read none fails; one that read some
/// ends as it would.
// uses-cert: stamp GOLD 6D8A-D47B-526B-8B37
TEST(ScanSkips, nothingReadButSkipsFailsTheJob)
{
    radio::ScanSkips skips;
    EXPECT_EQ(skips.verdict(ScanStep::Done), ScanStep::Done);
    static_cast<void>(skips.noteRefusal(kFault));
    EXPECT_EQ(skips.verdict(ScanStep::Done), ScanStep::Failed);
    EXPECT_EQ(skips.verdict(ScanStep::Partial), ScanStep::Partial);
    skips.noteRead();
    EXPECT_EQ(skips.verdict(ScanStep::Done), ScanStep::Done);
}

/// The last refusal is kept, with its channel, command and error.
// uses-cert: stamp GOLD FB23-7D1A-122F-C2D1
TEST(ScanSkips, keepsTheLastRefusal)
{
    radio::ScanSkips skips;
    EXPECT_FALSE(skips.lastFault().has_value());
    const radio::ScanFault other{
        core::Frequency<core::kHz>{radio::kFmBandBottomKhz},
        radio::kOpFmRsqStatus, radio::RadioError::CommandRejected};
    static_cast<void>(skips.noteRefusal(kFault));
    static_cast<void>(skips.noteRefusal(other));
    ASSERT_TRUE(skips.lastFault().has_value());
    EXPECT_EQ(skips.lastFault()->command, radio::kOpFmRsqStatus);
    EXPECT_EQ(skips.lastFault()->error, radio::RadioError::CommandRejected);
}

}  // namespace
