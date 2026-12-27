// uses-cert: stamp-file GOLD 91C9-8C8A-E0E4-F491
/// @file
/// K6 of scansione-completa-correzione.md, RED until K7: a channel the chip
/// refuses is skipped and the full FM scan goes on. Today any refusal ends
/// the scan as Failed (tune_failed) and its list is lost.

#include <gtest/gtest.h>

#include "fm_fault_band.hpp"

namespace {

using radio::ScanCompleteness;
using radio::ScanState;

/// R-FM: the FM_TUNE_FREQ of the name pass refused on the middle station.
// uses-cert: stamp GOLD DEF5-04DA-6BF9-E596
TEST(FmScanSkip, aRefusedNameTuneLeavesThatStationWithoutAName)
{
    radio_test::ScanServiceRig rig;
    radio_test::airThreeNamed(rig);
    rig.faults.refuseOnce(radio_test::kBandTuneOp, radio_test::kMidStation);

    radio_test::scanWholeFm(rig);

    EXPECT_EQ(rig.faults.given(), 1U);
    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.report().completeness, ScanCompleteness::Incomplete);
    ASSERT_EQ(rig.listed(), radio_test::kThreeStations);
    EXPECT_EQ(rig.nameAt(1), "");
    EXPECT_EQ(rig.nameAt(2), radio_test::kHighName);
}

/// R-FM2: the FM_RSQ_STATUS of the search refused on the middle station.
// uses-cert: stamp GOLD 86CE-54EE-765A-9FFF
TEST(FmScanSkip, aRefusedLookSkipsItsChannelAndTheScanGoesOn)
{
    radio_test::ScanServiceRig rig;
    radio_test::airThreeNamed(rig);
    rig.faults.refuseOnce(radio_test::kBandRsqOp, radio_test::kMidStation);

    radio_test::scanWholeFm(rig);

    EXPECT_EQ(rig.faults.given(), 1U);
    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.report().completeness, ScanCompleteness::Incomplete);
    ASSERT_EQ(rig.listed(), 2U);
    EXPECT_EQ(rig.khzAt(1), radio_test::kHighStationKhz);
}

/// R-FM2: one refusal less than the limit, then a station that answers.
// uses-cert: stamp GOLD 73EC-9729-C146-8F8F
TEST(FmScanSkip, refusalsInARowBelowTheLimitAreSkipped)
{
    radio_test::ScanServiceRig rig;
    radio_test::airRefusingLooks(rig, radio::kScanFailuresInARow - 1);
    rig.band.air(radio_test::kHighStation);

    radio_test::scanWholeFm(rig);

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.report().completeness, ScanCompleteness::Incomplete);
    ASSERT_EQ(rig.listed(), 1U);
    EXPECT_EQ(rig.khzAt(0), radio_test::kHighStationKhz);
}

/// R-FM2: the limit of refusals in a row ends the scan with its error, and
/// only then: the station after them is never looked at.
// uses-cert: stamp GOLD D424-A28D-ECB4-51F5
TEST(FmScanSkip, theLimitOfRefusalsInARowEndsTheScan)
{
    radio_test::ScanServiceRig rig;
    radio_test::airRefusingLooks(rig, radio::kScanFailuresInARow + 1);

    radio_test::scanWholeFm(rig);

    EXPECT_EQ(rig.report().state, ScanState::Failed);
    EXPECT_EQ(rig.faults.given(), radio::kScanFailuresInARow);
}

}  // namespace
