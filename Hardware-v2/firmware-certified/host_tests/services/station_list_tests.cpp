// uses-cert: stamp-file GOLD A8C5-3047-2C18-6734
/// @file
/// Tests of the ordered list of saved stations.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "station_test_constants.hpp"
#include "svc/station_list.hpp"

namespace {

using namespace station_test;
using svc::Station;
using svc::StationList;
using svc::StationListError;

/// A different FM station for each number.
// uses-cert: stamp GOLD 533F-93EE-4D4C-1E76
Station numbered(std::size_t number)
{
    const auto offset =
        static_cast<std::uint32_t>(number) * kListSpacingKhz;
    return *Station::fm(kLowestFmKhz + offset,
                        *svc::StationName::create(kName));
}

/// The numbered station, on a preset key.
// uses-cert: stamp GOLD 6003-71BD-CE40-7BA4
Station onKey(std::size_t number, int key)
{
    return *Station::fm(*numbered(number).fmKhz(),
                        *svc::StationName::create(kName),
                        *svc::PresetSlot::create(key));
}

/// A list with the stations 0, 1, 2 and 3.
// uses-cert: stamp GOLD 4887-219F-1804-BEA4
StationList fewStations()
{
    StationList list;
    for (std::size_t number = 0; number < kFewStations; ++number) {
        EXPECT_TRUE(list.add(numbered(number)).has_value());
    }
    return list;
}

/// The frequencies of the list, in its order.
// uses-cert: stamp GOLD 2EEA-60BD-BFF9-CDD9
std::vector<std::optional<std::uint32_t>> order(const StationList& list)
{
    std::vector<std::optional<std::uint32_t>> khz;
    for (const auto& station : list.stations()) {
        khz.push_back(station.fmKhz());
    }
    return khz;
}

/// The frequencies of the numbered stations, in the order given.
template <typename... Numbers>
// uses-cert: stamp GOLD 98FB-DD1C-C0FC-97EA
std::vector<std::optional<std::uint32_t>> orderOf(Numbers... numbers)
{
    return {numbered(numbers).fmKhz()...};
}

}  // namespace

/// Stations are kept in the order they were added.
// uses-cert: stamp GOLD A65A-B7CF-1D69-A57D
TEST(StationListTest, KeepsStationsInTheOrderAdded)
{
    StationList list;
    ASSERT_TRUE(list.add(numbered(0)).has_value());
    ASSERT_TRUE(list.add(numbered(1)).has_value());
    ASSERT_EQ(list.stations().size(), 2);
    EXPECT_EQ(list.stations()[0].fmKhz(), numbered(0).fmKhz());
    EXPECT_EQ(list.stations()[1].fmKhz(), numbered(1).fmKhz());
}

/// The list holds 20 stations and refuses the next one.
// uses-cert: stamp GOLD 9C73-C15F-4004-506A
TEST(StationListTest, RefusesTheStationBeyondCapacity)
{
    StationList list;
    for (std::size_t number = 0; number < kListCapacity; ++number) {
        ASSERT_TRUE(list.add(numbered(number)).has_value());
    }
    EXPECT_EQ(list.add(numbered(kListCapacity)).error(),
              StationListError::Full);
    EXPECT_EQ(list.stations().size(), kListCapacity);
}

/// The same broadcast cannot be saved twice.
// uses-cert: stamp GOLD 7B32-9FA8-C011-FC9C
TEST(StationListTest, RefusesTheSameTuneTarget)
{
    StationList list;
    ASSERT_TRUE(list.add(numbered(0)).has_value());
    EXPECT_EQ(list.add(numbered(0)).error(), StationListError::Duplicate);
    EXPECT_EQ(list.stations().size(), 1);
}

/// A preset key belongs to one station; stations without a key are free.
// uses-cert: stamp GOLD 7156-10D3-08A4-E41C
TEST(StationListTest, RefusesAKeyAlreadyTaken)
{
    StationList list;
    ASSERT_TRUE(list.add(onKey(0, kLowestSlot)).has_value());
    ASSERT_TRUE(list.add(numbered(1)).has_value());
    ASSERT_TRUE(list.add(numbered(2)).has_value());
    EXPECT_EQ(list.add(onKey(kFourth, kLowestSlot)).error(),
              StationListError::SlotInUse);
    EXPECT_TRUE(list.add(onKey(kFourth, kHighestSlot)).has_value());
}

/// Removing a station keeps the others in order.
// uses-cert: stamp GOLD B433-6E08-CB14-08E2
TEST(StationListTest, RemovesByPosition)
{
    StationList list = fewStations();
    ASSERT_TRUE(list.removeAt(1).has_value());
    EXPECT_EQ(order(list), orderOf(0U, kThird, kFourth));
}

/// There is nothing to remove past the end.
// uses-cert: stamp GOLD DDCD-EAE9-B1D5-BBDC
TEST(StationListTest, RefusesToRemovePastTheEnd)
{
    StationList list = fewStations();
    EXPECT_EQ(list.removeAt(kFewStations).error(),
              StationListError::NotFound);
    EXPECT_EQ(list.stations().size(), kFewStations);
}

/// The station moves to its new position and the others close up.
// uses-cert: stamp GOLD 18B8-3029-148C-D5F0
TEST(StationListTest, ReordersToTheExactOrder)
{
    StationList list = fewStations();
    ASSERT_TRUE(list.reorder(0, kThird).has_value());
    EXPECT_EQ(order(list), orderOf(1U, kThird, 0U, kFourth));
    ASSERT_TRUE(list.reorder(kThird, 0).has_value());
    EXPECT_EQ(order(list), orderOf(0U, 1U, kThird, kFourth));
}

/// Moving a station onto itself changes nothing.
// uses-cert: stamp GOLD 1E62-6A78-F727-39EA
TEST(StationListTest, ReorderOntoItselfChangesNothing)
{
    StationList list = fewStations();
    ASSERT_TRUE(list.reorder(1, 1).has_value());
    EXPECT_EQ(order(list), orderOf(0U, 1U, kThird, kFourth));
}

/// Both positions must hold a station.
// uses-cert: stamp GOLD CCF9-E104-F8EA-4753
TEST(StationListTest, RefusesToReorderPastTheEnd)
{
    StationList list = fewStations();
    EXPECT_EQ(list.reorder(kFewStations, 0).error(),
              StationListError::NotFound);
    EXPECT_EQ(list.reorder(0, kFewStations).error(),
              StationListError::NotFound);
    EXPECT_EQ(order(list), orderOf(0U, 1U, kThird, kFourth));
}
