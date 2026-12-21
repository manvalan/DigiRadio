// uses-cert: stamp-file GOLD F8D9-C8A7-0E07-8D37
/// @file
/// Tests of the ordered list of saved stations.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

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
