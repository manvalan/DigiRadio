// uses-cert: stamp-file GOLD 0BF5-1F03-74B1-2734
/// @file
/// Host tests of the measure command.

#include <gtest/gtest.h>

#include "calibration_rig.hpp"

namespace {

using radio::ListeningPolicy;
using radio_test::CalibrationRig;
using radio_test::errorOf;
using radio_test::measure;
using radio_test::proposalOf;
using radio_test::station;

/// The command that tunes FM for the rig to listen.
// uses-cert: stamp GOLD 1897-2ECA-06A2-3F84
radio::RadioCommand listenToFm()
{
    return radio::command::TuneFm{station(radio_test::kMidKhz)};
}

/// The command that tunes DAB.
// uses-cert: stamp GOLD E160-9296-5502-A801
radio::RadioCommand listenToDab()
{
    return radio::command::TuneDab{
        *radio::DabChannel::fromIndex(radio_test::kLastIndex)};
}

/// A second station with that many steps.
// uses-cert: stamp GOLD C901-E23C-2A09-7EEF
radio::CommandStatus measureTwo(CalibrationRig& rig, std::int8_t steps)
{
    rig.chip.replies().hearStation(radio_test::kSecondStationUnits, steps);
    return rig.run(measure(ListeningPolicy::Keep,
                           station(radio_test::kSecondStationKhz)));
}

}  // namespace

// uses-cert: stamp GOLD 4ADA-D986-1B63-4468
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

// uses-cert: stamp GOLD 746F-9510-2168-C183
TEST(CrystalMeasure, WithTheAnalogSideOffTouchesNothing)
{
    CalibrationRig rig;
    rig.seams.analog.on = false;
    const auto status = rig.run(measure(ListeningPolicy::Interrupt));
    EXPECT_EQ(errorOf(status), radio::XtalError::AnalogOff);
    EXPECT_EQ(rig.chip.transfers(), 0);
}

// uses-cert: stamp GOLD 760C-41EF-5298-6278
TEST(CrystalMeasure, RefusesToInterruptUnlessAsked)
{
    CalibrationRig rig;
    ASSERT_TRUE(rig.run(listenToFm()).outcome.has_value());
    const std::size_t before = rig.chip.transfers();
    const auto status = rig.run(measure(ListeningPolicy::Keep));
    EXPECT_EQ(errorOf(status), radio::XtalError::Listening);
    EXPECT_EQ(rig.chip.transfers(), before);
}

// uses-cert: stamp GOLD 028A-4282-ED2C-652E
TEST(CrystalMeasure, GivesTheFmStationBack)
{
    CalibrationRig rig;
    ASSERT_TRUE(rig.run(listenToFm()).outcome.has_value());
    const auto status = rig.run(measure(ListeningPolicy::Interrupt));
    EXPECT_EQ(proposalOf(status).restore, radio::RestoreOutcome::Restored);
    EXPECT_EQ(status.health.chip.band, radio::Band::Fm);
    EXPECT_EQ(status.health.chip.run, radio::ChipRun::Booted);
}

// uses-cert: stamp GOLD 734A-CD86-39C0-E4C9
TEST(CrystalMeasure, GivesTheDabServiceBack)
{
    CalibrationRig rig;
    ASSERT_TRUE(rig.run(listenToDab()).outcome.has_value());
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

// uses-cert: stamp GOLD 0A18-1E0F-07EF-E989
TEST(CrystalMeasure, UsesTheMeanOfTwoStationsThatAgree)
{
    CalibrationRig rig;
    const auto status = measureTwo(rig, radio_test::kNearSteps);
    const auto proposal = proposalOf(status);
    EXPECT_EQ(proposal.stations, radio::StationCount::Two);
    EXPECT_EQ(proposal.measured.value(), radio_test::kTwoStationPpm);
}

// uses-cert: stamp GOLD FC33-C14B-64C1-76C1
TEST(CrystalMeasure, RefusesTwoStationsThatDisagree)
{
    CalibrationRig rig;
    const auto status = measureTwo(rig, radio_test::kFarSteps);
    EXPECT_EQ(errorOf(status), radio::XtalError::StationsDisagree);
}

// uses-cert: stamp GOLD 7241-D6CD-6829-D000
TEST(CrystalMeasure, RefusesAWeakStation)
{
    CalibrationRig rig;
    const auto status = rig.run(radio::command::Calibration{
        radio::command::MeasureCrystal{station(radio_test::kMidKhz),
                                       std::nullopt,
                                       ListeningPolicy::Keep}});
    EXPECT_EQ(errorOf(status), radio::XtalError::WeakSignal);
}

// uses-cert: stamp GOLD BE27-A599-9294-6615
TEST(CrystalMeasure, TellsATuneThatNeverEnds)
{
    CalibrationRig rig;
    rig.chip.replies().withholdStc();
    const auto status = rig.run(measure(ListeningPolicy::Keep));
    EXPECT_EQ(errorOf(status), radio::XtalError::TuneFailed);
}

// uses-cert: stamp GOLD C87F-B79E-9EF3-38DC
TEST(CrystalMeasure, TellsAChipThatDoesNotBoot)
{
    CalibrationRig rig;
    rig.bench.chip.script().refused = radio_test::kSeenPowerUp;
    const auto status = rig.run(measure(ListeningPolicy::Keep));
    EXPECT_EQ(errorOf(status), radio::XtalError::BootFailed);
}
