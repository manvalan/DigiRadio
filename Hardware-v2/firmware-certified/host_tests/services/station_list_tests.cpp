// uses-cert: stamp-file GOLD 8B4A-3BE7-5BF4-8DB4
/// @file
/// Tests of the ordered list of saved stations.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "typed_values.hpp"
#include "station_test_constants.hpp"
#include "svc/station_list.hpp"

namespace {

/// The frequency of each station of a list.
using Frequencies = std::vector<std::optional<core::Frequency<core::kHz>>>;

using svc_test::at;

using namespace station_test;
using svc::Station;
using svc::StationList;
using svc::StationListError;

/// A different FM station for each number.
// uses-cert: stamp GOLD AFF8-A2CA-B25C-F59C
Station numbered(std::size_t number)
{
    const auto offset =
        kListSpacingKhz * static_cast<std::int32_t>(number);
    return *Station::fm(kLowestFmKhz + offset,
                        *svc::StationName::make(kName));
}

/// The numbered station, on a preset key.
// uses-cert: stamp GOLD DC5D-F07C-B308-67EE
Station onKey(std::size_t number, int key)
{
    return *Station::fm(*numbered(number).fmFrequency(),
                        *svc::StationName::make(kName),
                        *svc::PresetSlot::make(key));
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
// uses-cert: stamp GOLD 8924-E086-33B6-BB7E
Frequencies order(const StationList& list)
{
    Frequencies khz;
    for (const auto& station : list.stations()) {
        khz.push_back(station.fmFrequency());
    }
    return khz;
}

/// The frequencies of the numbered stations, in the order given.
template <typename... Numbers>
// uses-cert: stamp GOLD DD24-4C80-E47D-0835
Frequencies orderOf(Numbers... numbers)
{
    return {numbered(numbers).fmFrequency()...};
}

}  // namespace

/// Stations are kept in the order they were added.
// uses-cert: stamp GOLD 2E59-F6FF-C951-7375
TEST(StationListTest, KeepsStationsInTheOrderAdded)
{
    StationList list;
    ASSERT_TRUE(list.add(numbered(0)).has_value());
    ASSERT_TRUE(list.add(numbered(1)).has_value());
    ASSERT_EQ(list.stations().size(), 2);
    EXPECT_EQ(list.stations()[0].fmFrequency(), numbered(0).fmFrequency());
    EXPECT_EQ(list.stations()[1].fmFrequency(), numbered(1).fmFrequency());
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
// uses-cert: stamp GOLD 0D04-B802-1E9E-6338
TEST(StationListTest, RemovesByPosition)
{
    StationList list = fewStations();
    ASSERT_TRUE(list.removeAt(at(1)).has_value());
    EXPECT_EQ(order(list), orderOf(0U, kThird, kFourth));
}

/// There is nothing to remove past the end.
// uses-cert: stamp GOLD 1AC5-84EC-D990-7C23
TEST(StationListTest, RefusesToRemovePastTheEnd)
{
    StationList list = fewStations();
    EXPECT_EQ(list.removeAt(at(kFewStations)).error(),
              StationListError::NotFound);
    EXPECT_EQ(list.stations().size(), kFewStations);
}

/// The station moves to its new position and the others close up.
// uses-cert: stamp GOLD 9652-353F-D5BD-A89C
TEST(StationListTest, ReordersToTheExactOrder)
{
    StationList list = fewStations();
    ASSERT_TRUE(list.reorder(at(0), at(kThird)).has_value());
    EXPECT_EQ(order(list), orderOf(1U, kThird, 0U, kFourth));
    ASSERT_TRUE(list.reorder(at(kThird), at(0)).has_value());
    EXPECT_EQ(order(list), orderOf(0U, 1U, kThird, kFourth));
}

/// Moving a station onto itself changes nothing.
// uses-cert: stamp GOLD BE9A-FABE-4043-AAD6
TEST(StationListTest, ReorderOntoItselfChangesNothing)
{
    StationList list = fewStations();
    ASSERT_TRUE(list.reorder(at(1), at(1)).has_value());
    EXPECT_EQ(order(list), orderOf(0U, 1U, kThird, kFourth));
}

/// Both positions must hold a station.
// uses-cert: stamp GOLD 96D3-4C5D-39BD-6F96
TEST(StationListTest, RefusesToReorderPastTheEnd)
{
    StationList list = fewStations();
    EXPECT_EQ(list.reorder(at(kFewStations), at(0)).error(),
              StationListError::NotFound);
    EXPECT_EQ(list.reorder(at(0), at(kFewStations)).error(),
              StationListError::NotFound);
    EXPECT_EQ(order(list), orderOf(0U, 1U, kThird, kFourth));
}
