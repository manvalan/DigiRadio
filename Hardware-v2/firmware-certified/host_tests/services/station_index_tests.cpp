// uses-cert: stamp-file GOLD 1E38-AA6F-E1EF-54D5
/// @file
/// StationIndex: the preset of the app, a position in the station list, and
/// the target an alarm keeps (sveglie-timer-ora.md, V5 and §10 "Indice").
#include <gtest/gtest.h>

#include <vector>

#include "station_test_constants.hpp"
#include "svc/station_constants.hpp"
#include "svc/station_index.hpp"

namespace {

using namespace station_test;
using svc::AlarmTableError;
using svc::StationIndex;
using svc::StationPosition;

/// An FM station some spacings above the bottom of the band.
// uses-cert: stamp GOLD 0CEE-57AC-D56F-2C59
svc::Station fmAt(std::size_t spacings)
{
    const auto offset = kListSpacingKhz * static_cast<int>(spacings);
    return *svc::Station::fm(kLowestFmKhz + offset,
                             *svc::StationName::make(kName));
}

/// A DAB station of the channel of the tests and the given service.
// uses-cert: stamp GOLD 2BF5-7500-53B5-8FC7
svc::Station dabOf(std::uint32_t service)
{
    const svc::DabTarget target{*radio::DabChannel::fromIndex(kDabIndex),
                                service, kComponentId};
    return *svc::Station::dab(target, *svc::StationName::make(kName));
}

/// The position, which the tests build only in range.
// uses-cert: stamp GOLD 05CA-D4FB-9C6F-1D80
StationPosition at(std::size_t index)
{
    return *StationPosition::make(index);
}

}  // namespace

// uses-cert: stamp GOLD 8C33-2AFF-AA79-0596
TEST(StationPosition, CoversTheRoomOfTheList)
{
    EXPECT_TRUE(StationPosition::make(0).has_value());
    EXPECT_TRUE(StationPosition::make(svc::kMaxStations - 1).has_value());
    EXPECT_EQ(StationPosition::make(svc::kMaxStations).error(),
              AlarmTableError::BadPreset);
}

// uses-cert: stamp GOLD 1B2D-B7BF-CC9F-2AE9
TEST(StationIndex, APresetPicksTheStationAtItsPosition)
{
    // List [A,B,C], PUT preset 1 saves B.
    const std::vector<svc::Station> list{fmAt(0), fmAt(1), fmAt(2)};

    EXPECT_EQ(StationIndex::targetAt(list, at(1)), list[1].tuneTarget());
}

// uses-cert: stamp GOLD CE95-ACE6-0F19-3920
TEST(StationIndex, APresetPastTheListIsRefused)
{
    const std::vector<svc::Station> list{fmAt(0), fmAt(1), fmAt(2)};

    EXPECT_EQ(StationIndex::targetAt(list, at(kFourth)).error(),
              AlarmTableError::BadPreset);
    EXPECT_EQ(StationIndex::targetAt({}, at(0)).error(),
              AlarmTableError::BadPreset);
}

// uses-cert: stamp GOLD 031A-6148-65A5-59C0
TEST(StationIndex, AfterAReorderTheTargetHasItsNewPosition)
{
    // [A,B,C] becomes [B,A,C]: the GET gives preset 0 for B.
    const auto b = fmAt(1).tuneTarget();
    const std::vector<svc::Station> list{fmAt(1), fmAt(0), fmAt(2)};

    EXPECT_EQ(StationIndex::positionOf(list, b), at(0));
}

// uses-cert: stamp GOLD 92D8-6FD1-ABC0-730E
TEST(StationIndex, AfterARemovalTheTargetHasNoPosition)
{
    const auto b = fmAt(1).tuneTarget();
    const std::vector<svc::Station> list{fmAt(0), fmAt(2)};

    EXPECT_FALSE(StationIndex::positionOf(list, b).has_value());
}

// uses-cert: stamp GOLD B9E4-6E93-35F0-73D6
TEST(StationIndex, TheResyncOfTheAppKeepsThePosition)
{
    // The app removes every station and adds them again in order: new
    // objects with the same values tune the same targets.
    const std::vector<svc::Station> before{fmAt(0), dabOf(kServiceId),
                                           fmAt(2)};
    const auto kept = StationIndex::targetAt(before, at(1));
    const std::vector<svc::Station> after{fmAt(0), dabOf(kServiceId),
                                          fmAt(2)};

    ASSERT_TRUE(kept.has_value());
    EXPECT_EQ(StationIndex::positionOf(after, *kept), at(1));
}

// uses-cert: stamp GOLD B98F-5131-8D6B-BE66
TEST(StationIndex, AnotherServiceOfTheSameChannelIsAnotherStation)
{
    const auto kept = dabOf(kServiceId).tuneTarget();
    const std::vector<svc::Station> list{dabOf(kOtherServiceId)};

    EXPECT_FALSE(StationIndex::positionOf(list, kept).has_value());
}

// uses-cert: stamp GOLD 922B-017A-C305-3C66
TEST(StationIndex, TwoEqualStationsGiveTheFirstPosition)
{
    const auto a = fmAt(0).tuneTarget();
    const std::vector<svc::Station> list{fmAt(1), fmAt(0), fmAt(0)};

    EXPECT_EQ(StationIndex::positionOf(list, a), at(1));
}
