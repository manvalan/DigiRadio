// uses-cert: stamp-file GOLD 62C1-DE75-B6A3-CFA5
/// @file
/// K6 of scansione-completa-correzione.md, RED until K7: the tune that
/// PlaybackResume sends by itself during a scan is refused Busy and the
/// scan goes on. Today it ends the scan as Failed (tune_failed).

#include <gtest/gtest.h>

#include "scan_takeover_rig.hpp"

namespace {

/// R-RESUME: refused, the scan untouched, and it ends well.
// uses-cert: stamp GOLD A56C-8F9E-AC9D-8544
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

}  // namespace
