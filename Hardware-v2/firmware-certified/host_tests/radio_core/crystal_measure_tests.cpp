// uses-cert: stamp-file GOLD 6EFD-07B9-EB43-3857
/// @file
/// Host tests of the measure command.

#include <gtest/gtest.h>

#include "person_tunes.hpp"

#include "calibration_rig.hpp"

namespace {

using radio_test::tuneLastDab;
using radio::ListeningPolicy;
using radio_test::CalibrationRig;
using radio_test::errorOf;
using radio_test::measure;
using radio_test::proposalOf;
using radio_test::station;

/// The command that tunes FM for the rig to listen.
// uses-cert: stamp GOLD F80D-D174-C2B8-AEF4
radio::RadioCommand listenToFm()
{
    return radio::command::TuneFm{station(radio_test::kMidKhz),
                                  radio::TuneOrigin::Person};
}

/// A second station with that many steps.
// uses-cert: stamp GOLD 7128-66BD-004B-54F7
radio::CommandStatus measureTwo(CalibrationRig& rig, std::int8_t steps)
{
    rig.chip.replies().hearStation(radio_test::kSecondStationUnits, steps);
    return rig.run(measure(ListeningPolicy::Keep,
                           station(radio_test::kSecondStationKhz)));
}

}  // namespace

// uses-cert: stamp GOLD BAC2-3AD1-1ADE-8B72
TEST(CrystalMeasure, ProposesWithoutStoringOrChangingAnything)
{
    CalibrationRig rig;
    const auto status = rig.run(measure(ListeningPolicy::Keep));
    ASSERT_TRUE(status.calibration.has_value());
    const auto proposal = proposalOf(status);
    EXPECT_EQ(proposal.measured.value(), radio_test::kOneStationPpm);
    EXPECT_EQ(proposal.proposed.crystal.value().value(),
              radio_test::kOneStationHertz);
    EXPECT_EQ(proposal.stations, radio::StationCount::One);
    EXPECT_EQ(proposal.restore, radio::RestoreOutcome::NothingToRestore);
    EXPECT_FALSE(rig.seams.store.saved.has_value());
    EXPECT_EQ(rig.seams.crystal.powerUp(), radio_test::kBootParams);
    EXPECT_EQ(status.health.chip.run, radio::ChipRun::NotBooted);
}

// uses-cert: stamp GOLD 1930-95E6-0607-2412
TEST(CrystalMeasure, WithTheAnalogSideOffTouchesNothing)
{
    CalibrationRig rig;
    rig.seams.analog.on = false;
    const auto status = rig.run(measure(ListeningPolicy::Interrupt));
    EXPECT_EQ(errorOf(status), radio::XtalError::AnalogOff);
    EXPECT_EQ(rig.chip.transfers(), 0);
}

// uses-cert: stamp GOLD 8050-EF23-A790-B893
TEST(CrystalMeasure, RefusesToInterruptUnlessAsked)
{
    CalibrationRig rig;
    ASSERT_TRUE(rig.run(listenToFm()).outcome.has_value());
    const std::size_t before = rig.chip.transfers();
    const auto status = rig.run(measure(ListeningPolicy::Keep));
    EXPECT_EQ(errorOf(status), radio::XtalError::Listening);
    EXPECT_EQ(rig.chip.transfers(), before);
}

// uses-cert: stamp GOLD 7511-EFB2-4FEF-883B
TEST(CrystalMeasure, GivesTheFmStationBack)
{
    CalibrationRig rig;
    ASSERT_TRUE(rig.run(listenToFm()).outcome.has_value());
    const auto status = rig.run(measure(ListeningPolicy::Interrupt));
    EXPECT_EQ(proposalOf(status).restore, radio::RestoreOutcome::Restored);
    EXPECT_EQ(status.health.chip.band, radio::Band::Fm);
    EXPECT_EQ(status.health.chip.run, radio::ChipRun::Booted);
}

// uses-cert: stamp GOLD 0A33-31A9-5331-63A1
TEST(CrystalMeasure, GivesTheDabServiceBack)
{
    CalibrationRig rig;
    ASSERT_TRUE(rig.run(tuneLastDab()).outcome.has_value());
    ASSERT_TRUE(
        rig.run(radio::command::LoadServices{}).outcome.has_value());
    ASSERT_TRUE(rig.run(radio::command::StartService{
                            {radio_test::kFirstServiceId,
                             radio_test::kFirstComponents[0]}})
                    .outcome.has_value());
    rig.bench.journal.clear();
    const auto status = rig.run(measure(ListeningPolicy::Interrupt));
    EXPECT_EQ(proposalOf(status).restore, radio::RestoreOutcome::Restored);
    EXPECT_EQ(status.health.chip.band, radio::Band::Dab);
    EXPECT_EQ(rig.opcodes().back(), radio_test::kSeenStart);
}

// uses-cert: stamp GOLD 2837-6C9C-E918-828F
TEST(CrystalMeasure, UsesTheMeanOfTwoStationsThatAgree)
{
    CalibrationRig rig;
    const auto status = measureTwo(rig, radio_test::kNearSteps);
    const auto proposal = proposalOf(status);
    EXPECT_EQ(proposal.stations, radio::StationCount::Two);
    EXPECT_EQ(proposal.measured.value(), radio_test::kTwoStationPpm);
}

// uses-cert: stamp GOLD A0C0-67C4-7AB4-BFE6
TEST(CrystalMeasure, RefusesTwoStationsThatDisagree)
{
    CalibrationRig rig;
    const auto status = measureTwo(rig, radio_test::kFarSteps);
    EXPECT_EQ(errorOf(status), radio::XtalError::StationsDisagree);
}

// uses-cert: stamp GOLD C39D-3161-3473-EC2C
TEST(CrystalMeasure, RefusesAWeakStation)
{
    CalibrationRig rig;
    const auto status = rig.run(radio::command::Calibration{
        radio::command::MeasureCrystal{station(radio_test::kMidKhz),
                                       std::nullopt,
                                       ListeningPolicy::Keep}});
    EXPECT_EQ(errorOf(status), radio::XtalError::WeakSignal);
}

// uses-cert: stamp GOLD 9AC6-1F33-3BED-E8E6
TEST(CrystalMeasure, TellsATuneThatNeverEnds)
{
    CalibrationRig rig;
    rig.chip.replies().withholdStc();
    const auto status = rig.run(measure(ListeningPolicy::Keep));
    EXPECT_EQ(errorOf(status), radio::XtalError::TuneFailed);
}

// uses-cert: stamp GOLD 1664-E426-F8CB-BE51
TEST(CrystalMeasure, TellsAChipThatDoesNotBoot)
{
    CalibrationRig rig;
    rig.bench.chip.script().refused = radio_test::kSeenPowerUp;
    const auto status = rig.run(measure(ListeningPolicy::Keep));
    EXPECT_EQ(errorOf(status), radio::XtalError::BootFailed);
}

/// Characterization before the crystal job (Q12): a measure proposes only
/// a new XTAL_FREQ; IBIAS and CTUN stay those of the boot.
// uses-cert: stamp GOLD C1CF-504D-EEFD-0BC6
TEST(CrystalMeasure, ProposesOnlyTheFrequencyOfToday)
{
    CalibrationRig rig;
    const auto proposal = proposalOf(rig.run(measure(ListeningPolicy::Keep)));
    EXPECT_EQ(proposal.proposed.bias, radio_test::kBootParams.bias);
    EXPECT_EQ(proposal.proposed.trim, radio_test::kBootParams.trim);
    EXPECT_NE(proposal.proposed.crystal, radio_test::kBootParams.crystal);
}
