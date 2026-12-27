// uses-cert: stamp-file GOLD E356-DAB4-3C9B-F937
/// @file
/// Host tests of the count of the channels a scan job skips.

#include <gtest/gtest.h>

#include <cstddef>

#include "radio/scan_constants.hpp"
#include "radio/scan_skips.hpp"

namespace {

using radio::ScanStep;

/// Refusals below the limit in a row are skipped; the limit ends the job.
// uses-cert: stamp GOLD D779-DDDA-FF57-1A39
TEST(ScanSkips, theLimitInARowEndsTheJob)
{
    radio::ScanSkips skips;
    for (std::size_t i = 1; i < radio::kScanFailuresInARow; ++i) {
        EXPECT_EQ(skips.noteRefusal(), ScanStep::Continue);
    }
    EXPECT_EQ(skips.noteRefusal(), ScanStep::Failed);
    EXPECT_EQ(skips.skipped(), radio::kScanFailuresInARow);
}

/// A channel read between refusals starts the row again.
// uses-cert: stamp GOLD 736B-7C20-608E-1BA0
TEST(ScanSkips, aReadChannelStartsTheRowAgain)
{
    radio::ScanSkips skips;
    for (std::size_t i = 1; i < radio::kScanFailuresInARow; ++i) {
        static_cast<void>(skips.noteRefusal());
    }
    skips.noteRead();
    EXPECT_EQ(skips.noteRefusal(), ScanStep::Continue);
}

/// A job that skipped channels and read none fails; one that read some
/// ends as it would.
// uses-cert: stamp GOLD FEBF-BF54-CA29-9466
TEST(ScanSkips, nothingReadButSkipsFailsTheJob)
{
    radio::ScanSkips skips;
    EXPECT_EQ(skips.verdict(ScanStep::Done), ScanStep::Done);
    static_cast<void>(skips.noteRefusal());
    EXPECT_EQ(skips.verdict(ScanStep::Done), ScanStep::Failed);
    EXPECT_EQ(skips.verdict(ScanStep::Partial), ScanStep::Partial);
    skips.noteRead();
    EXPECT_EQ(skips.verdict(ScanStep::Done), ScanStep::Done);
}

}  // namespace
