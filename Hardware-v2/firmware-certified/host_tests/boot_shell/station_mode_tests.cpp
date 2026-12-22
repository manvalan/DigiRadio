// uses-cert: stamp-file GOLD A2C3-8759-EDF8-8EAD
/// @file
/// Tests of stationModeFor: the station start keeps an access point on.
#include <gtest/gtest.h>

#include "boot_shell/station_mode.hpp"

namespace {

using boot_shell::RadioMode;
using boot_shell::stationModeFor;

}  // namespace

// uses-cert: stamp GOLD 39FC-17B5-C6BF-9C29
TEST(StationMode, WithNoModeTheRadioIsAStation)
{
    EXPECT_EQ(stationModeFor(RadioMode::None), RadioMode::Station);
}

// uses-cert: stamp GOLD BE5A-360E-CA7C-A8CB
TEST(StationMode, AStationStaysAStation)
{
    EXPECT_EQ(stationModeFor(RadioMode::Station), RadioMode::Station);
}

// uses-cert: stamp GOLD 9D99-9876-67D4-ABF3
TEST(StationMode, AnAccessPointGainsTheStation)
{
    EXPECT_EQ(stationModeFor(RadioMode::AccessPoint),
              RadioMode::AccessPointAndStation);
}

// uses-cert: stamp GOLD B259-8C56-8C26-E24F
TEST(StationMode, AccessPointAndStationStayBoth)
{
    EXPECT_EQ(stationModeFor(RadioMode::AccessPointAndStation),
              RadioMode::AccessPointAndStation);
}
