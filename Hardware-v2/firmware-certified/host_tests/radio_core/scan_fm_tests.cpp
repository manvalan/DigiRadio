// uses-cert: stamp-file GOLD 2270-8E26-4B93-835E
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

/// The stations of the list.
// uses-cert: stamp GOLD 4998-1133-31BD-0D42
std::size_t listed(const radio_test::ScanServiceRig& rig)
{
    std::array<std::optional<radio::FoundFm>, radio::kScanFmCapacity> out{};
    return rig.base.seams.scans.box.copyFm(0, out);
}

/// The frequency of a listed station, in kHz.
// uses-cert: stamp GOLD AFF5-85CE-5EF8-9B2A
std::int32_t khzAt(const radio_test::ScanServiceRig& rig, std::size_t place)
{
    return rig.station(place)->frequency.frequency().value();
}

/// Scans a band with these stations on it.
template <typename... Units>
// uses-cert: stamp GOLD 880F-68A5-C44D-3675
void scan(radio_test::ScanServiceRig& rig, Units... units)
{
    (rig.band.air(units), ...);
    ASSERT_TRUE(rig.start(kFull));
    rig.runToEnd();
}

// uses-cert: stamp GOLD 68FF-A778-08CB-0578
TEST(ScanFm, listsEveryStationAndTheBottomChannel)
{
    radio_test::ScanServiceRig rig;

    scan(rig, radio_test::kBandBottomUnits, radio_test::kLowStation,
         radio_test::kHighStation);

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(listed(rig), radio_test::kThreeStations);
    EXPECT_EQ(khzAt(rig, 0), radio::kFmBandBottomKhz);
}

// uses-cert: stamp GOLD 4CCF-7E4D-EE0D-FE7F
TEST(ScanFm, endsOnAnEmptyBand)
{
    radio_test::ScanServiceRig rig;

    scan(rig);

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(listed(rig), 0U);
}

// uses-cert: stamp GOLD 4268-FB03-7173-FEF3
TEST(ScanFm, mergesNeighbouringChannelsKeepingTheStrongest)
{
    radio_test::ScanServiceRig rig;
    rig.band.air(radio_test::kMidStation,
                 {radio_test::kBandStrongRssi, radio_test::kWeakerSnr});
    rig.band.air(radio_test::kMidNeighbour);

    ASSERT_TRUE(rig.start(kFull));
    rig.runToEnd();

    ASSERT_EQ(listed(rig), 1U);
    EXPECT_EQ(khzAt(rig, 0), radio_test::kMidNeighbourKhz);
}

// uses-cert: stamp GOLD F253-9248-1CC0-0720
TEST(ScanFm, leavesOutAWeakChannel)
{
    radio_test::ScanServiceRig rig;
    rig.band.air(radio_test::kMidStation,
                 {radio_test::kBandStrongRssi, radio_test::kTooLowSnr});

    ASSERT_TRUE(rig.start(kFull));
    rig.runToEnd();

    EXPECT_EQ(listed(rig), 0U);
}

// uses-cert: stamp GOLD 7B26-B659-4D4B-394C
TEST(ScanFm, keepsSixtyFourOfSixtyFiveAndSaysSo)
{
    radio_test::ScanServiceRig rig;
    for (std::size_t i = 0; i <= radio::kScanFmCapacity; ++i) {
        rig.band.air(static_cast<std::uint16_t>(
            radio_test::kLowStation + i * radio_test::kApartUnits));
    }

    ASSERT_TRUE(rig.start(kFull));
    rig.runToEnd();

    EXPECT_EQ(listed(rig), radio::kScanFmCapacity);
    EXPECT_EQ(rig.report().completeness,
              radio::ScanCompleteness::Incomplete);
}

// uses-cert: stamp GOLD F83D-0EF0-464D-050F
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
    EXPECT_EQ(listed(rig), 1U);
}

/// Name of a listed station.
// uses-cert: stamp GOLD B84B-7074-88E6-AB90
std::string nameAt(const radio_test::ScanServiceRig& rig,
                   std::size_t place)
{
    const radio::FoundFm station = *rig.station(place);
    return std::string(station.name.text());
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

// uses-cert: stamp GOLD CA12-539F-4526-4844
TEST(ScanFmNames, namesThoseThatSpeakAndLeavesTheOthers)
{
    radio_test::ScanServiceRig rig;
    airTwo(rig);

    ASSERT_TRUE(rig.start(kFull));
    rig.runToEnd();

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(nameAt(rig, 0), "");
    EXPECT_EQ(nameAt(rig, 1), radio_test::kMidName);
}

// uses-cert: stamp GOLD 5765-BCDB-2DD0-9BD8
TEST(ScanFmNames, findsAStationByItsNameAndStaysOnIt)
{
    radio_test::ScanServiceRig rig;
    airTwo(rig);

    ASSERT_TRUE(rig.start(find(radio_test::kMidPart)));
    rig.runToEnd();

    ASSERT_TRUE(rig.report().tally.match.has_value());
    EXPECT_EQ(khzAt(rig, *rig.report().tally.match),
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
// uses-cert: stamp GOLD 4972-66A3-7B7D-F9B9
TEST(ScanFmRds, aSeekForgetsTheStationItLeaves)
{
    radio_test::ScanServiceRig rig;
    airTwo(rig);
    const auto low = radio::FmFrequency::make(
        core::Frequency<core::kHz>{radio_test::kLowStationKhz});
    rig.names.tell(radio_test::kLowStation, radio_test::kMidName);
    ASSERT_TRUE(rig.give(radio::command::TuneFm{*low}).outcome);
    ASSERT_TRUE(hearName(rig));

    ASSERT_TRUE(rig.start({.kind = radio::ScanKind::Seek}));
    rig.runToEnd();

    EXPECT_FALSE(rig.base.service.publications().programme.name.has_value());
}

}  // namespace
