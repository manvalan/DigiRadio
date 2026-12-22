// uses-cert: stamp-file GOLD 770C-C1CB-40F3-85B9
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
// uses-cert: stamp GOLD 3D6D-0F6E-B801-A450
std::size_t listed(const radio_test::ScanServiceRig& rig)
{
    std::array<std::optional<radio::FoundFm>, radio::kScanFmCapacity> out{};
    return rig.base.seams.scans.box.copyFm(0, out);
}

/// The frequency of a listed station, in kHz.
// uses-cert: stamp GOLD E494-6653-9C46-0633
std::int32_t khzAt(const radio_test::ScanServiceRig& rig, std::size_t place)
{
    return rig.station(place)->frequency.frequency().value();
}

/// Scans a band with these stations on it.
template <typename... Units>
// uses-cert: stamp GOLD 796E-D018-0129-3CA4
void scan(radio_test::ScanServiceRig& rig, Units... units)
{
    (rig.band.air(units), ...);
    ASSERT_TRUE(rig.start(kFull));
    rig.runToEnd();
}

// uses-cert: stamp GOLD 05CE-47F7-8B36-228E
TEST(ScanFm, listsEveryStationAndTheBottomChannel)
{
    radio_test::ScanServiceRig rig;

    scan(rig, radio_test::kBandBottomUnits, radio_test::kLowStation,
         radio_test::kHighStation);

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(listed(rig), radio_test::kThreeStations);
    EXPECT_EQ(khzAt(rig, 0), radio::kFmBandBottomKhz);
}

// uses-cert: stamp GOLD 29FF-EE6D-7BF6-530F
TEST(ScanFm, endsOnAnEmptyBand)
{
    radio_test::ScanServiceRig rig;

    scan(rig);

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(listed(rig), 0U);
}

// uses-cert: stamp GOLD 345E-2A0F-61E2-FD89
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

// uses-cert: stamp GOLD C08B-D93E-7340-26A5
TEST(ScanFm, leavesOutAWeakChannel)
{
    radio_test::ScanServiceRig rig;
    rig.band.air(radio_test::kMidStation,
                 {radio_test::kBandStrongRssi, radio_test::kTooLowSnr});

    ASSERT_TRUE(rig.start(kFull));
    rig.runToEnd();

    EXPECT_EQ(listed(rig), 0U);
}

// uses-cert: stamp GOLD 72CF-6A72-E390-C41E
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

// uses-cert: stamp GOLD 0721-0153-6520-A9F9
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
// uses-cert: stamp GOLD 1249-5C89-4F38-8414
std::string nameAt(const radio_test::ScanServiceRig& rig,
                   std::size_t place)
{
    const radio::FoundFm station = *rig.station(place);
    return std::string(station.name.text());
}

/// A search by a name.
// uses-cert: stamp GOLD C1FA-1B91-2F4D-B00C
radio::ScanRequest find(std::string_view name)
{
    return {.kind = radio::ScanKind::Find,
            .name = radio::StationText::fitted(name)};
}

/// A band of two stations, the higher one with a name in its RDS.
// uses-cert: stamp GOLD 6237-61D8-02A4-3551
void airTwo(radio_test::ScanServiceRig& rig)
{
    rig.band.air(radio_test::kLowStation);
    rig.band.air(radio_test::kMidStation);
    rig.names.tell(radio_test::kMidStation, radio_test::kMidName);
}

// uses-cert: stamp GOLD 0071-DA5D-CF52-0913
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

// uses-cert: stamp GOLD 2F75-BB7A-3957-9E67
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

// uses-cert: stamp GOLD 01D8-A8B0-55E2-AA5A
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
// uses-cert: stamp GOLD 128A-0698-1B4F-056A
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
// uses-cert: stamp GOLD 44E1-AB37-FD8C-694F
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
