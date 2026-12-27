// uses-cert: stamp-file GOLD 72BC-8C03-C22A-A3A5
/// @file
/// What stays a failed full FM scan (tune_failed), today and after K7 of
/// scansione-completa-correzione.md: a scan in which every station failed.

#include <gtest/gtest.h>

#include "fm_fault_band.hpp"

namespace {

using radio::ScanState;

/// Every station the search stops on refuses its look, fewer than the
/// limit in a row: nothing could be read, the scan fails.
// uses-cert: stamp GOLD F329-92D6-327E-E3A1
TEST(ScanFmFailure, everyStationRefusingItsLookFailsTheScan)
{
    radio_test::ScanServiceRig rig;
    radio_test::airRefusingLooks(rig, radio::kScanFailuresInARow - 1);

    radio_test::scanWholeFm(rig);

    EXPECT_EQ(rig.report().state, ScanState::Failed);
}

/// Every station refuses the tune of the name pass: the scan fails.
// uses-cert: stamp GOLD 64E1-4FB8-8DC5-3001
TEST(ScanFmFailure, everyStationRefusingItsNameTuneFailsTheScan)
{
    radio_test::ScanServiceRig rig;
    radio_test::airThreeNamed(rig);
    rig.faults.refuseOnce(radio_test::kBandTuneOp, radio_test::kLowStation);
    rig.faults.refuseOnce(radio_test::kBandTuneOp, radio_test::kMidStation);
    rig.faults.refuseOnce(radio_test::kBandTuneOp, radio_test::kHighStation);

    radio_test::scanWholeFm(rig);

    EXPECT_EQ(rig.report().state, ScanState::Failed);
}

}  // namespace
