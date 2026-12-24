// uses-cert: stamp-file GOLD 4AA0-ED96-AD5C-FC5E
/// @file
/// Tests of stationModeFor: the station start keeps an access point on.
#include <gtest/gtest.h>

#include "boot_shell/station_mode.hpp"

namespace {

using boot_shell::RadioMode;
using boot_shell::stationModeFor;

}  // namespace

// uses-cert: stamp GOLD 28D3-B57A-BF60-EB67
TEST(StationMode, WithNoModeTheRadioIsAStation)
{
    EXPECT_EQ(stationModeFor(RadioMode::None), RadioMode::Station);
}

// uses-cert: stamp GOLD 4E8A-9313-D30B-89D5
TEST(StationMode, AStationStaysAStation)
{
    EXPECT_EQ(stationModeFor(RadioMode::Station), RadioMode::Station);
}

// uses-cert: stamp GOLD 01EF-2061-8D1B-1979
TEST(StationMode, AnAccessPointGainsTheStation)
{
    EXPECT_EQ(stationModeFor(RadioMode::AccessPoint),
              RadioMode::AccessPointAndStation);
}

// uses-cert: stamp GOLD 4B83-B6A9-70F5-5281
TEST(StationMode, AccessPointAndStationStayBoth)
{
    EXPECT_EQ(stationModeFor(RadioMode::AccessPointAndStation),
              RadioMode::AccessPointAndStation);
}
