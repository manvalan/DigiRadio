// uses-cert: stamp-file GOLD 4087-4351-4293-DEC3
/// @file
/// Host tests of the full FM scan.

#include <gtest/gtest.h>

#include <array>
#include <string>

#include "radio/rds_job.hpp"
#include "scan_service_rig.hpp"

namespace {

using radio::ScanState;

/// A full FM scan.
constexpr radio::ScanRequest kFull{.kind = radio::ScanKind::Full};

/// Scans a band with these stations on it.
template <typename... Units>
// uses-cert: stamp GOLD 880F-68A5-C44D-3675
void scan(radio_test::ScanServiceRig& rig, Units... units)
{
    (rig.band.air(units), ...);
    ASSERT_TRUE(rig.start(kFull));
    rig.runToEnd();
}

// uses-cert: stamp GOLD 2354-5168-5AED-4B74
TEST(ScanFm, listsEveryStationAndTheBottomChannel)
{
    radio_test::ScanServiceRig rig;

    scan(rig, radio_test::kBandBottomUnits, radio_test::kLowStation,
         radio_test::kHighStation);

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.listed(), radio_test::kThreeStations);
    EXPECT_EQ(rig.khzAt(0), radio::kFmBandBottomKhz);
}

// uses-cert: stamp GOLD 9F7B-46A4-7672-5B60
TEST(ScanFm, endsOnAnEmptyBand)
{
    radio_test::ScanServiceRig rig;

    scan(rig);

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.listed(), 0U);
}

// uses-cert: stamp GOLD 3A3E-BDE9-4E55-39FF
TEST(ScanFm, mergesNeighbouringChannelsKeepingTheStrongest)
{
    radio_test::ScanServiceRig rig;
    rig.band.air(radio_test::kMidStation,
                 {radio_test::kBandStrongRssi, radio_test::kWeakerSnr});
    rig.band.air(radio_test::kMidNeighbour);

    ASSERT_TRUE(rig.start(kFull));
    rig.runToEnd();

    ASSERT_EQ(rig.listed(), 1U);
    EXPECT_EQ(rig.khzAt(0), radio_test::kMidNeighbourKhz);
}

// uses-cert: stamp GOLD 5094-165B-D263-ED8E
TEST(ScanFm, leavesOutAWeakChannel)
{
    radio_test::ScanServiceRig rig;
    rig.band.air(radio_test::kMidStation,
                 {radio_test::kBandStrongRssi, radio_test::kTooLowSnr});

    ASSERT_TRUE(rig.start(kFull));
    rig.runToEnd();

    EXPECT_EQ(rig.listed(), 0U);
}

// uses-cert: stamp GOLD 76CF-12A1-271B-D3ED
TEST(ScanFm, keepsSixtyFourOfSixtyFiveAndSaysSo)
{
    radio_test::ScanServiceRig rig;
    for (std::size_t i = 0; i <= radio::kScanFmCapacity; ++i) {
        rig.band.air(static_cast<std::uint16_t>(
            radio_test::kLowStation + i * radio_test::kApartUnits));
    }

    ASSERT_TRUE(rig.start(kFull));
    rig.runToEnd();

    EXPECT_EQ(rig.listed(), radio::kScanFmCapacity);
    EXPECT_EQ(rig.report().completeness,
              radio::ScanCompleteness::Incomplete);
}

// uses-cert: stamp GOLD 78BC-6C6B-D64D-585C
TEST(ScanFm, givesThePartialListWhenItsTimeEnds)
{
    radio_test::ScanServiceRig rig;
    rig.band.air(radio_test::kBandBottomUnits);
    rig.band.air(radio_test::kHighStation);
    rig.band.slowDown(radio_test::kSlowLooks);
    auto request = kFull;
    request.budget = radio_test::kShortBudget;

    ASSERT_TRUE(rig.start(request));
    rig.runToEnd();

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.report().completeness,
              radio::ScanCompleteness::Incomplete);
    EXPECT_EQ(rig.listed(), 1U);
}

/// A search by a name.
// uses-cert: stamp GOLD 3B20-C75A-AB2B-36E1
radio::ScanRequest find(std::string_view name)
{
    return {.kind = radio::ScanKind::Find,
            .name = radio::StationText::fitted(name)};
}

/// A band of two stations, the higher one with a name in its RDS.
// uses-cert: stamp GOLD 57CD-FEAB-9B0D-E289
void airTwo(radio_test::ScanServiceRig& rig)
{
    rig.band.air(radio_test::kLowStation);
    rig.band.air(radio_test::kMidStation);
    rig.names.tell(radio_test::kMidStation, radio_test::kMidName);
}

// uses-cert: stamp GOLD F54F-C002-A3CD-FAB3
TEST(ScanFmNames, namesThoseThatSpeakAndLeavesTheOthers)
{
    radio_test::ScanServiceRig rig;
    airTwo(rig);

    ASSERT_TRUE(rig.start(kFull));
    rig.runToEnd();

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.nameAt(0), "");
    EXPECT_EQ(rig.nameAt(1), radio_test::kMidName);
}

// uses-cert: stamp GOLD 5F04-B05E-86A2-B1F7
TEST(ScanFmNames, findsAStationByItsNameAndStaysOnIt)
{
    radio_test::ScanServiceRig rig;
    airTwo(rig);

    ASSERT_TRUE(rig.start(find(radio_test::kMidPart)));
    rig.runToEnd();

    ASSERT_TRUE(rig.report().tally.match.has_value());
    EXPECT_EQ(rig.khzAt(*rig.report().tally.match),
              radio_test::kMidStationKhz);
    EXPECT_EQ(rig.band.tuned(), radio_test::kMidStation);
}

// uses-cert: stamp GOLD A2E3-2FDE-ECFC-0A02
TEST(ScanFmNames, saysWhenNoStationHasTheName)
{
    radio_test::ScanServiceRig rig;
    airTwo(rig);

    ASSERT_TRUE(rig.start(find(radio_test::kAbsentName)));
    rig.runToEnd();

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_FALSE(rig.report().tally.match.has_value());
}

/// Gives the RDS job its turns until the name is heard.
// uses-cert: stamp GOLD 998F-F7BE-C735-C625
bool hearName(radio_test::ScanServiceRig& rig)
{
    radio::RdsBox box;
    radio::RdsJob job{box};
    for (std::size_t turn = 0;
         turn < radio_test::kMostTurns && !box.snapshot().name; ++turn) {
        static_cast<void>(rig.base.service.poll(job));
    }
    return box.snapshot().name.has_value();
}

/// A seek leaves the station without a tune: its RDS goes all the same.
// uses-cert: stamp GOLD C3D6-823A-DFA7-B22C
TEST(ScanFmRds, aSeekForgetsTheStationItLeaves)
{
    radio_test::ScanServiceRig rig;
    airTwo(rig);
    const auto low = radio::FmFrequency::make(
        core::Frequency<core::kHz>{radio_test::kLowStationKhz});
    rig.names.tell(radio_test::kLowStation, radio_test::kMidName);
    ASSERT_TRUE(
        rig.give(radio::command::TuneFm{*low, radio::TuneOrigin::Person})
            .outcome);
    ASSERT_TRUE(hearName(rig));

    ASSERT_TRUE(rig.start({.kind = radio::ScanKind::Seek}));
    rig.runToEnd();

    EXPECT_FALSE(rig.base.service.publications().programme.name.has_value());
}

}  // namespace
