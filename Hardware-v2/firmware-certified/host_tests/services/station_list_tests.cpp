// uses-cert: stamp-file GOLD 1BCC-BB49-519B-DF4F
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
// uses-cert: stamp GOLD FE4F-9719-822C-3A9C
Station numbered(std::size_t number)
{
    const auto offset =
        kListSpacingKhz * static_cast<std::int32_t>(number);
    return *Station::fm(kLowestFmKhz + offset,
                        *svc::StationName::make(kName));
}

/// The numbered station, on a preset key.
// uses-cert: stamp GOLD CD1F-5510-DCD9-354A
Station onKey(std::size_t number, int key)
{
    return *Station::fm(*numbered(number).fmFrequency(),
                        *svc::StationName::make(kName),
                        *svc::PresetSlot::make(key));
}

/// A list with the stations 0, 1, 2 and 3.
// uses-cert: stamp GOLD 44F8-D0C9-0085-0AA5
StationList fewStations()
{
    StationList list;
    for (std::size_t number = 0; number < kFewStations; ++number) {
        EXPECT_TRUE(list.add(numbered(number)).has_value());
    }
    return list;
}

/// The frequencies of the list, in its order.
// uses-cert: stamp GOLD 4EF0-7DBC-2A2B-EC14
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
// uses-cert: stamp GOLD E89F-A43A-256A-CA5C
Frequencies orderOf(Numbers... numbers)
{
    return {numbered(numbers).fmFrequency()...};
}

}  // namespace

/// Stations are kept in the order they were added.
// uses-cert: stamp GOLD 9A04-3081-E522-A77A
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
// uses-cert: stamp GOLD 0D14-30BE-7684-FA0C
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
// uses-cert: stamp GOLD 46CF-F403-56CE-8CD6
TEST(StationListTest, RefusesTheSameTuneTarget)
{
    StationList list;
    ASSERT_TRUE(list.add(numbered(0)).has_value());
    EXPECT_EQ(list.add(numbered(0)).error(), StationListError::Duplicate);
    EXPECT_EQ(list.stations().size(), 1);
}

/// A preset key belongs to one station; stations without a key are free.
// uses-cert: stamp GOLD 7FA6-C3A1-1F24-4F2A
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
// uses-cert: stamp GOLD 579E-C7E2-D19F-1E8F
TEST(StationListTest, RemovesByPosition)
{
    StationList list = fewStations();
    ASSERT_TRUE(list.removeAt(at(1)).has_value());
    EXPECT_EQ(order(list), orderOf(0U, kThird, kFourth));
}

/// There is nothing to remove past the end.
// uses-cert: stamp GOLD 942C-21DE-12D6-9523
TEST(StationListTest, RefusesToRemovePastTheEnd)
{
    StationList list = fewStations();
    EXPECT_EQ(list.removeAt(at(kFewStations)).error(),
              StationListError::NotFound);
    EXPECT_EQ(list.stations().size(), kFewStations);
}

/// The station moves to its new position and the others close up.
// uses-cert: stamp GOLD EB7F-3019-5A79-98CB
TEST(StationListTest, ReordersToTheExactOrder)
{
    StationList list = fewStations();
    ASSERT_TRUE(list.reorder(at(0), at(kThird)).has_value());
    EXPECT_EQ(order(list), orderOf(1U, kThird, 0U, kFourth));
    ASSERT_TRUE(list.reorder(at(kThird), at(0)).has_value());
    EXPECT_EQ(order(list), orderOf(0U, 1U, kThird, kFourth));
}

/// Moving a station onto itself changes nothing.
// uses-cert: stamp GOLD BC95-398C-38BF-2038
TEST(StationListTest, ReorderOntoItselfChangesNothing)
{
    StationList list = fewStations();
    ASSERT_TRUE(list.reorder(at(1), at(1)).has_value());
    EXPECT_EQ(order(list), orderOf(0U, 1U, kThird, kFourth));
}

/// Both positions must hold a station.
// uses-cert: stamp GOLD DF9C-88F2-DAFE-7E58
TEST(StationListTest, RefusesToReorderPastTheEnd)
{
    StationList list = fewStations();
    EXPECT_EQ(list.reorder(at(kFewStations), at(0)).error(),
              StationListError::NotFound);
    EXPECT_EQ(list.reorder(at(0), at(kFewStations)).error(),
              StationListError::NotFound);
    EXPECT_EQ(order(list), orderOf(0U, 1U, kThird, kFourth));
}
