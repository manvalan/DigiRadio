// uses-cert: stamp-file GOLD A441-1621-8D81-5CF2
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

}  // namespace

/// Stations are kept in the order they were added.
// uses-cert: stamp GOLD 2D6C-19BC-BCB8-F47E
TEST(StationListTest, KeepsStationsInTheOrderAdded)
{
    StationList list;
    ASSERT_TRUE(list.add(numbered(0)).has_value());
    ASSERT_TRUE(list.add(numbered(1)).has_value());
    ASSERT_EQ(list.stations().size(), 2);
    EXPECT_EQ(list.stations()[0].fmKhz(), numbered(0).fmKhz());
    EXPECT_EQ(list.stations()[1].fmKhz(), numbered(1).fmKhz());
}
