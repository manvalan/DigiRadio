// uses-cert: stamp-file GOLD 61E0-D758-B11A-A959
/// @file
/// Host tests of the CTUN search of the crystal job, on the chip of the rig.

#include <algorithm>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "crystal_search_rig.hpp"
#include "radio/crystal_constants.hpp"
#include "radio/crystal_math.hpp"

namespace {

using radio::XtalError;
using radio_test::CrystalSearchRig;
using radio_test::crystalJob;
using radio_test::searchJob;

/// -14, -16, -18 ppm at CTUN 0, 4 and 8: lower with more CTUN.
// uses-cert: stamp GOLD 11B2-8394-A03C-6FAF
std::int8_t lowCrystal(std::uint8_t trim)
{
    return static_cast<std::int8_t>(radio_test::kLowSteps -
                                    trim / radio_test::kTrimPerStep);
}

/// +10, +4, -2 ppm at CTUN 0, 4 and 8.
// uses-cert: stamp GOLD 8922-53DD-CB4B-5F0C
std::int8_t highCrystal(std::uint8_t trim)
{
    return static_cast<std::int8_t>(
        radio_test::kHighSteps -
        radio_test::kCrossingSlope * trim / radio_test::kTrimPerStep);
}

/// +80 ppm at CTUN 0, 2 ppm less every 4.
// uses-cert: stamp GOLD E59E-F821-B25D-6C40
std::int8_t comingCrystal(std::uint8_t trim)
{
    return static_cast<std::int8_t>(radio_test::kComingSteps -
                                    trim / radio_test::kTrimPerComingStep);
}

/// 60 ppm off whatever the CTUN.
// uses-cert: stamp GOLD 78FA-EC4F-0DD6-6537
std::int8_t outCrystal(std::uint8_t)
{
    return radio_test::kOutSteps;
}

/// Runs the search on a crystal and gives its findings.
// uses-cert: stamp GOLD 4FD5-C25F-8D9F-F202
radio::CrystalFindings searchOn(CrystalSearchRig& rig)
{
    EXPECT_TRUE(rig.start(searchJob()));
    static_cast<void>(rig.turns(radio_test::kCrystalJobTurns));
    return rig.findings();
}

/// The CTUN of the points.
// uses-cert: stamp GOLD 8340-0EF1-F8B0-9F36
std::vector<std::uint8_t> trimsOf(const radio::CrystalFindings& found)
{
    std::vector<std::uint8_t> trims;
    for (std::size_t place = 0; place < found.trims.size(); ++place) {
        trims.push_back(found.trims.at(place).trim.value());
    }
    return trims;
}

/// The command that tunes FM for the rig to listen.
// uses-cert: stamp GOLD 0648-08CA-EF54-B2D8
radio::RadioCommand listenToMid()
{
    return radio::command::TuneFm{radio_test::station(radio_test::kMidKhz),
                                  radio::TuneOrigin::Person};
}

}  // namespace

/// A low crystal: CTUN 0 stays, then XTAL_FREQ corrects its -14 ppm.
// uses-cert: stamp GOLD B402-ED6D-D73A-A1BE
TEST(CrystalSearch, ALowCrystalKeepsTheLowestTrim)
{
    CrystalSearchRig rig(lowCrystal);
    const auto found = searchOn(rig);
    EXPECT_EQ(trimsOf(found), (std::vector<std::uint8_t>{
                                  0, radio_test::kTrim4, radio_test::kTrim8}));
    ASSERT_TRUE(found.proposal.has_value());
    auto base = radio_test::kBootParams;
    base.trim = radio::CrystalTrim::fixed(0);
    const core::Deviation<core::ppm> low{2 * radio_test::kLowSteps};
    EXPECT_EQ(found.proposal->measured, low);
    EXPECT_EQ(found.proposal->proposed, *radio::proposeCrystal(base, low));
    EXPECT_EQ(found.proposal->kind, radio::ProposalKind::Changes);
    EXPECT_FALSE(rig.seams.store.saved.has_value());
    EXPECT_EQ(rig.seams.crystal.powerUp(), radio_test::kBootParams);
}

/// The chip boots with each trial and then with the winner, and the job
/// ends with the chip in reset so that the values in use come back.
// uses-cert: stamp GOLD 78C2-9708-584F-4E66
TEST(CrystalSearch, BootsEachTrialThenTheWinner)
{
    CrystalSearchRig rig(lowCrystal);
    static_cast<void>(searchOn(rig));
    const std::vector<std::uint8_t> boots{radio_test::kBootCtun, 0,
                                          radio_test::kTrim4,
                                          radio_test::kTrim8, 0};
    EXPECT_EQ(rig.trims, boots);
    EXPECT_EQ(rig.service.health().chip.run, radio::ChipRun::NotBooted);
}

/// The error changes sign at CTUN 8: the closest to zero wins.
// uses-cert: stamp GOLD 85B2-B780-438C-D1B8
TEST(CrystalSearch, ChoosesTheTrimClosestToZero)
{
    CrystalSearchRig rig(highCrystal);
    const auto found = searchOn(rig);
    EXPECT_EQ(trimsOf(found).size(), radio_test::kLowTrials);
    ASSERT_TRUE(found.proposal.has_value());
    EXPECT_EQ(found.proposal->proposed.trim.value(), radio_test::kTrim8);
}

/// An error that only comes closer is followed up to the top of the range.
// uses-cert: stamp GOLD F21E-D65E-0676-6D65
TEST(CrystalSearch, StopsAtTheTopOfTheRange)
{
    CrystalSearchRig rig(comingCrystal);
    const auto found = searchOn(rig);
    EXPECT_EQ(found.trims.size(), radio::kTrimCandidates);
    ASSERT_TRUE(found.proposal.has_value());
    EXPECT_EQ(found.proposal->proposed.trim.value(), radio_test::kTrim60);
    EXPECT_EQ(rig.report().progress.value(), radio::kScanWholePercent);
}

/// No CTUN within the spread: OutOfLimits, no proposal.
// uses-cert: stamp GOLD B0E8-5EF7-B8FC-048C
TEST(CrystalSearch, RefusesACrystalOutOfLimits)
{
    CrystalSearchRig rig(outCrystal);
    const auto found = searchOn(rig);
    EXPECT_EQ(found.trims.size(), radio::kTrimCandidates);
    EXPECT_EQ(found.error, XtalError::OutOfLimits);
    EXPECT_FALSE(found.proposal.has_value());
    EXPECT_EQ(rig.report().state, radio::ScanState::Failed);
}

/// The output is muted at every tune of the job, after each of its boots.
// uses-cert: stamp GOLD B5AD-52C7-FBDD-B32B
TEST(CrystalSearch, NoTuneOfTheJobSounds)
{
    CrystalSearchRig rig(lowCrystal);
    static_cast<void>(searchOn(rig));
    ASSERT_EQ(rig.mutedTunes.size(), radio_test::kLowTrials + 1);
    EXPECT_TRUE(std::ranges::all_of(rig.mutedTunes,
                                    [](bool muted) { return muted; }));
}

/// A boot that fails: BootFailed, and what played comes back with the
/// values in use.
// uses-cert: stamp GOLD B5AA-47D9-5FC6-1A75
TEST(CrystalSearch, AFailedBootGivesBackTheValuesInUse)
{
    CrystalSearchRig rig(lowCrystal);
    ASSERT_TRUE(rig.run(listenToMid()).outcome.has_value());
    rig.chip.duringTransfer([&rig] {
        const auto& sent = rig.bench.chip.powerUpSent();
        auto& refused = rig.bench.chip.script().refused;
        refused.reset();
        if (!sent.empty() &&
            sent[radio_test::kPowerUpTrimAt] == radio_test::kTrim4) {
            refused = radio_test::kSeenPowerUp;
        }
    });
    const auto found = searchOn(rig);
    EXPECT_EQ(found.error, XtalError::BootFailed);
    EXPECT_EQ(rig.bench.chip.powerUpSent()[radio_test::kPowerUpTrimAt],
              radio_test::kBootCtun);
    EXPECT_EQ(rig.service.health().chip.run, radio::ChipRun::Booted);
    EXPECT_EQ(rig.seams.crystal.powerUp(), radio_test::kBootParams);
}

/// A cancel during a trial: what played comes back with the values in use,
/// and nothing is stored.
// uses-cert: stamp GOLD 5933-71EF-7A69-C310
TEST(CrystalSearch, ACancelGivesBackTheValuesInUse)
{
    CrystalSearchRig rig(lowCrystal);
    ASSERT_TRUE(rig.run(listenToMid()).outcome.has_value());
    ASSERT_TRUE(rig.start(searchJob()));
    static_cast<void>(rig.turns(radio_test::kTurnsBeforeCancel));
    ASSERT_EQ(rig.trims.back(), 0);
    static_cast<void>(rig.run(radio::command::CancelScan{}));
    EXPECT_EQ(rig.findings().error, XtalError::Cancelled);
    EXPECT_EQ(rig.trims.back(), radio_test::kBootCtun);
    EXPECT_EQ(rig.service.health().chip.run, radio::ChipRun::Booted);
    EXPECT_FALSE(rig.seams.store.saved.has_value());
    EXPECT_EQ(rig.seams.crystal.powerUp(), radio_test::kBootParams);
}

/// Without the search no boot of the job: the CTUN in use stays.
// uses-cert: stamp GOLD CE9B-C88C-6AC0-F555
TEST(CrystalSearch, KeepBootsNothing)
{
    CrystalSearchRig rig(lowCrystal);
    ASSERT_TRUE(rig.start(crystalJob()));
    static_cast<void>(rig.turns(radio_test::kCrystalJobTurns));
    EXPECT_EQ(rig.trims,
              (std::vector<std::uint8_t>{radio_test::kBootCtun}));
    ASSERT_TRUE(rig.findings().proposal.has_value());
    EXPECT_EQ(rig.findings().proposal->proposed.trim,
              radio_test::kBootParams.trim);
    EXPECT_EQ(rig.findings().trims.size(), 0U);
}
