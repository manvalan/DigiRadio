// uses-cert: stamp-file GOLD 2542-3F1E-9C1F-FF85
/// @file
/// The commands during a full FM scan as they are today
/// (scansione-completa-correzione.md, table of the commands): what ends
/// the scan, what it survives, what is refused.

#include <gtest/gtest.h>

#include <optional>

#include "scan_takeover_rig.hpp"

namespace {

/// Characterization of today, which K7 replaces with the refusal of
/// scan_takeover_tests: the tune of the resume ends the scan as Failed,
/// which the band scan of the app answers as tune_failed.
// uses-cert: stamp GOLD CE07-82FA-7673-2466
TEST(ScanCommandTable, todayTheTuneOfTheResumeEndsTheScan)
{
    radio_test::TakeoverRig rig;

    EXPECT_TRUE(rig.endsTheScan(radio_test::resumeTune()));
}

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
