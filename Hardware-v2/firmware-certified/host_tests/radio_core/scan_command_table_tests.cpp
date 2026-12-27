// uses-cert: stamp-file GOLD D608-575C-F14D-6ACC
/// @file
/// The commands during a full FM scan (scansione-completa-correzione.md,
/// table of the commands): what ends the scan, what it survives, what is
/// refused. The tune of the resume is in scan_takeover_tests.

#include <gtest/gtest.h>

#include <optional>

#include "scan_takeover_rig.hpp"

namespace {

/// The tune of a person still interrupts the scan, after K7 too.
// uses-cert: stamp GOLD 1DE8-FEBB-5DC8-F0FB
TEST(ScanCommandTable, aTuneOfThePersonEndsTheScan)
{
    radio_test::TakeoverRig rig;

    EXPECT_TRUE(rig.endsTheScan(radio_test::personTune()));
}

/// So does a DAB tune of a person.
// uses-cert: stamp GOLD 34B2-860D-D255-43E5
TEST(ScanCommandTable, aDabTuneOfThePersonEndsTheScan)
{
    radio_test::TakeoverRig rig;

    EXPECT_TRUE(rig.endsTheScan(radio::command::TuneDab{
        *radio::DabChannel::fromIndex(radio_test::kFirstChannel),
        radio::TuneOrigin::Person}));
}

/// So does the service a person plays.
// uses-cert: stamp GOLD 4DF8-FE53-BFC5-2CCB
TEST(ScanCommandTable, aServiceOfThePersonEndsTheScan)
{
    radio_test::TakeoverRig rig;

    EXPECT_TRUE(rig.endsTheScan(radio::command::StartService{
        {radio_test::kFirstServiceId, radio_test::kFirstComponents[0]}}));
}

/// So does the stop of a person.
// uses-cert: stamp GOLD 3233-FC83-15CD-6765
TEST(ScanCommandTable, theStopOfThePersonEndsTheScan)
{
    radio_test::TakeoverRig rig;

    EXPECT_TRUE(rig.endsTheScan(radio::command::CancelScan{}));
}

/// The periodic refresh of the radio task leaves the scan running.
// uses-cert: stamp GOLD 093E-985E-FC9F-18BC
TEST(ScanCommandTable, aRefreshLeavesTheScanRunning)
{
    radio_test::TakeoverRig rig;

    static_cast<void>(rig.give(radio::command::Refresh{}));

    EXPECT_TRUE(rig.isScanning());
}

/// A calibration is already refused Busy during a scan, before the chip.
// uses-cert: stamp GOLD 7669-0B31-8FC2-FE6E
TEST(ScanCommandTable, aCalibrationIsRefusedBusyAndLeavesTheChipAlone)
{
    radio_test::TakeoverRig rig;
    const std::size_t before = rig.base.chip.transfers();
    const radio::command::MeasureCrystal measure{
        *radio::FmFrequency::make(
            core::Frequency<core::kHz>{radio_test::kMidStationKhz}),
        std::nullopt, radio::ListeningPolicy::Interrupt};

    const radio::CommandStatus status =
        rig.give(radio::command::Calibration{measure});

    ASSERT_FALSE(status.outcome.has_value());
    EXPECT_EQ(status.outcome.error(), radio::RadioError::Busy);
    EXPECT_EQ(rig.base.chip.transfers(), before);
    EXPECT_TRUE(rig.isScanning());
}

}  // namespace
