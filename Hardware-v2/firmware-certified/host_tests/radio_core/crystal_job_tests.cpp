// uses-cert: stamp-file GOLD 18EF-53AC-EB12-7E75
/// @file
/// Host tests of the crystal job: the measure of today, in turns.

#include <gtest/gtest.h>

#include "crystal_job_rig.hpp"
#include "radio/crystal_constants.hpp"

namespace {

using radio::ScanState;
using radio::XtalError;
using radio_test::CrystalJobRig;
using radio_test::crystalJob;
using radio_test::station;

/// The command that tunes FM for the rig to listen.
// uses-cert: stamp GOLD 9BAA-A664-140A-CD7B
radio::RadioCommand listenToMid()
{
    return radio::command::TuneFm{station(radio_test::kMidKhz),
                                  radio::TuneOrigin::Person};
}

/// A job on two stations, the second this many steps off.
// uses-cert: stamp GOLD 7E82-D452-CF1C-69DF
radio::CrystalFindings twoStations(CrystalJobRig& rig, std::int8_t steps)
{
    rig.chip.replies().hearStation(radio_test::kSecondStationUnits, steps);
    EXPECT_TRUE(
        rig.start(crystalJob(station(radio_test::kSecondStationKhz))));
    static_cast<void>(rig.turns(radio_test::kCrystalJobTurns));
    return rig.findings();
}

/// The channel of the last FM tune, in chip units.
// uses-cert: stamp GOLD F8D7-0A3B-80AF-B1C4
std::uint32_t tunedUnits(const CrystalJobRig& rig)
{
    const auto& tune = rig.chip.tune();
    return tune.at(radio_test::kTuneLowAt) |
           (tune.at(radio_test::kTuneHighAt) << radio_test::kByteBits);
}

}  // namespace

/// The job proposes what the measure of today proposes, and stores and
/// changes nothing.
// uses-cert: stamp GOLD EA09-A2F0-8502-D0EA
TEST(CrystalJob, ProposesWhatTheMeasureOfTodayProposes)
{
    radio_test::CalibrationRig today;
    const auto measure = radio_test::proposalOf(
        today.run(radio_test::measure(radio::ListeningPolicy::Keep)));
    CrystalJobRig rig;
    ASSERT_TRUE(rig.start(crystalJob()));
    static_cast<void>(rig.turns(radio_test::kCrystalJobTurns));
    const auto found = rig.findings();
    ASSERT_TRUE(found.proposal.has_value());
    EXPECT_EQ(found.proposal->proposed, measure.proposed);
    EXPECT_EQ(found.proposal->measured, measure.measured);
    EXPECT_EQ(found.proposal->measured.value(), radio_test::kOneStationPpm);
    EXPECT_EQ(found.base, radio_test::kBootParams);
    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.report().kind, radio::ScanKind::Crystal);
    EXPECT_FALSE(rig.seams.store.saved.has_value());
    EXPECT_EQ(rig.seams.crystal.powerUp(), radio_test::kBootParams);
}

/// Each turn is short, so that a cancel gets in: the tune, a slice of the
/// settle, or one reading and its pause.
// uses-cert: stamp GOLD 32FC-2499-55E6-C9D3
TEST(CrystalJob, GoesInShortTurns)
{
    CrystalJobRig rig;
    ASSERT_TRUE(rig.start(crystalJob()));
    EXPECT_LE(rig.longestTurnWait(), radio_test::kLongestTurnWaitMs);
    EXPECT_FALSE(rig.isRunning());
    EXPECT_TRUE(rig.findings().proposal.has_value());
}

/// The mean of two stations that agree.
// uses-cert: stamp GOLD 30FE-B0FB-8C1E-544B
TEST(CrystalJob, UsesTheMeanOfTwoStationsThatAgree)
{
    CrystalJobRig rig;
    const auto found = twoStations(rig, radio_test::kNearSteps);
    ASSERT_TRUE(found.proposal.has_value());
    EXPECT_EQ(found.proposal->stations, radio::StationCount::Two);
    EXPECT_EQ(found.proposal->measured.value(), radio_test::kTwoStationPpm);
    EXPECT_EQ(rig.report().progress.value(), radio::kScanWholePercent);
}

/// Two stations that disagree give no proposal.
// uses-cert: stamp GOLD 1A48-158C-357B-02B3
TEST(CrystalJob, RefusesTwoStationsThatDisagree)
{
    CrystalJobRig rig;
    const auto found = twoStations(rig, radio_test::kFarSteps);
    EXPECT_FALSE(found.proposal.has_value());
    EXPECT_EQ(found.error, XtalError::StationsDisagree);
    EXPECT_EQ(rig.report().state, ScanState::Failed);
}

/// A weak station gives no proposal.
// uses-cert: stamp GOLD 442F-C381-97FB-393C
TEST(CrystalJob, RefusesAWeakStation)
{
    CrystalJobRig rig;
    auto request = crystalJob();
    request.targets.crystal->first = station(radio_test::kMidKhz);
    ASSERT_TRUE(rig.start(request));
    static_cast<void>(rig.turns(radio_test::kCrystalJobTurns));
    EXPECT_EQ(rig.findings().error, XtalError::WeakSignal);
}

/// A tune that never ends.
// uses-cert: stamp GOLD A64D-7235-97F1-5959
TEST(CrystalJob, TellsATuneThatNeverEnds)
{
    CrystalJobRig rig;
    ASSERT_TRUE(rig.run(listenToMid()).outcome.has_value());
    rig.chip.replies().withholdStc();
    ASSERT_TRUE(rig.start(crystalJob()));
    static_cast<void>(rig.turns(radio_test::kCrystalJobTurns));
    EXPECT_EQ(rig.findings().error, XtalError::TuneFailed);
}

/// A cancel ends the job without a proposal; nothing is stored or changed.
// uses-cert: stamp GOLD F5B1-2D15-8583-244C
TEST(CrystalJob, ACancelStoresNothing)
{
    CrystalJobRig rig;
    ASSERT_TRUE(rig.start(crystalJob()));
    static_cast<void>(rig.turns(radio_test::kTurnsBeforeCancel));
    static_cast<void>(rig.run(radio::command::CancelScan{}));
    EXPECT_FALSE(rig.isRunning());
    EXPECT_EQ(rig.findings().error, XtalError::Cancelled);
    EXPECT_FALSE(rig.findings().proposal.has_value());
    EXPECT_FALSE(rig.seams.store.saved.has_value());
    EXPECT_EQ(rig.seams.crystal.powerUp(), radio_test::kBootParams);
    EXPECT_EQ(rig.report().state, ScanState::Failed);
}

/// A tune of a person takes the radio from the job: Cancelled.
// uses-cert: stamp GOLD 400A-2A75-EA15-3FFF
TEST(CrystalJob, ATuneOfAPersonEndsIt)
{
    CrystalJobRig rig;
    ASSERT_TRUE(rig.start(crystalJob()));
    static_cast<void>(rig.turns(radio_test::kTurnsBeforeCancel));
    ASSERT_TRUE(rig.run(listenToMid()).outcome.has_value());
    EXPECT_FALSE(rig.isRunning());
    EXPECT_EQ(rig.findings().error, XtalError::Cancelled);
}

/// What played comes back at the end.
// uses-cert: stamp GOLD 7231-24A2-C935-4E8C
TEST(CrystalJob, GivesTheFmStationBack)
{
    CrystalJobRig rig;
    ASSERT_TRUE(rig.run(listenToMid()).outcome.has_value());
    ASSERT_TRUE(rig.start(crystalJob()));
    static_cast<void>(rig.turns(radio_test::kCrystalJobTurns));
    const auto back = rig.service.health();
    EXPECT_EQ(back.chip.band, radio::Band::Fm);
    EXPECT_EQ(back.chip.run, radio::ChipRun::Booted);
    EXPECT_EQ(tunedUnits(rig), radio_test::kMidUnits);
}

/// A job whose time runs out gives no proposal.
// uses-cert: stamp GOLD D5D7-A14B-88C5-524E
TEST(CrystalJob, AJobOutOfTimeGivesNoProposal)
{
    CrystalJobRig rig;
    auto request = crystalJob();
    request.budget = radio_test::kShortCrystalBudget;
    ASSERT_TRUE(rig.start(request));
    static_cast<void>(rig.turns(radio_test::kCrystalJobTurns));
    EXPECT_EQ(rig.report().completeness,
              radio::ScanCompleteness::Incomplete);
    EXPECT_FALSE(rig.findings().proposal.has_value());
}

/// A crystal job needs its stations and FM.
// uses-cert: stamp GOLD 5796-0B91-133C-9E07
TEST(CrystalJob, NeedsItsStationsAndFm)
{
    CrystalJobRig rig;
    auto request = crystalJob();
    request.targets.crystal.reset();
    EXPECT_EQ(rig.start(request).error(), radio::RadioError::BadArgument);
    auto onDab = crystalJob();
    onDab.band = radio::Band::Dab;
    EXPECT_EQ(rig.start(onDab).error(), radio::RadioError::BadArgument);
}
