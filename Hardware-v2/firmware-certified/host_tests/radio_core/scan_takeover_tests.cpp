// uses-cert: stamp-file GOLD 7324-79EC-491A-3F34
/// @file
/// K6-K7 of scansione-completa-correzione.md: the tune that PlaybackResume
/// sends by itself during a scan is refused Busy and the scan goes on;
/// before K7 it ended the scan as Failed (tune_failed).

#include <gtest/gtest.h>

#include <cstddef>

#include "scan_takeover_rig.hpp"

namespace {

/// R-RESUME: refused, the scan untouched, and it ends well.
// uses-cert: stamp GOLD 71E6-B49B-4F5F-56FC
TEST(ScanTakeover, aTuneOfTheResumeIsRefusedAndTheScanGoesOn)
{
    radio_test::TakeoverRig rig;

    const radio::CommandStatus status = rig.give(radio_test::resumeTune());

    ASSERT_FALSE(status.outcome.has_value());
    EXPECT_EQ(status.outcome.error(), radio::RadioError::Busy);
    EXPECT_TRUE(rig.isScanning());
    rig.runToEnd();
    EXPECT_EQ(rig.report().state, radio::ScanState::Done);
    EXPECT_EQ(rig.listed(), radio_test::kThreeStations);
}

/// The refused tune reaches no chip: the scan keeps the radio, muted, and
/// the resume opens no output (condition 3 of the Architect).
// uses-cert: stamp GOLD CFF2-3D72-C120-E931
TEST(ScanTakeover, aRefusedTuneOfTheResumeLeavesTheChipAlone)
{
    radio_test::TakeoverRig rig;
    const std::size_t before = rig.base.chip.transfers();

    static_cast<void>(rig.give(radio_test::resumeTune()));

    EXPECT_EQ(rig.base.chip.transfers(), before);
}

/// Without a scan the tune of the resume tunes as any other.
// uses-cert: stamp GOLD 3411-1744-C0A7-8E66
TEST(ScanTakeover, withoutAScanATuneOfTheResumeTunes)
{
    radio_test::TakeoverRig rig;
    rig.runToEnd();

    EXPECT_TRUE(rig.give(radio_test::resumeTune()).outcome.has_value());
}

}  // namespace
