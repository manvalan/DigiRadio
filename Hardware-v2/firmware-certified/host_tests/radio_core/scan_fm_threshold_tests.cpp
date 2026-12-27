// uses-cert: stamp-file GOLD 28D9-E919-6E1B-725C
/// @file
/// Host tests of the signal an FM station needs to enter the scan list.

#include <gtest/gtest.h>

#include "scan_service_rig.hpp"

namespace {

/// A full FM scan.
constexpr radio::ScanRequest kFull{.kind = radio::ScanKind::Full};

/// Stations the scan lists when one with this signal is on the air.
// uses-cert: stamp GOLD 6401-AE64-9EC6-32AA
std::size_t listedWith(const radio_test::BandStation& station)
{
    radio_test::ScanServiceRig rig;
    rig.band.air(radio_test::kMidStation, station);
    EXPECT_TRUE(rig.start(kFull));
    rig.runToEnd();
    return rig.listed();
}

}  // namespace

/// R3: a station exactly on both thresholds is listed.
// uses-cert: stamp GOLD 1933-ACB9-7B3E-937F
TEST(ScanFmThreshold, listsAStationOnBothThresholds)
{
    EXPECT_EQ(listedWith({radio_test::kListEdgeRssi,
                          radio_test::kListEdgeSnr}),
              1U);
}

/// R3: one dBuV below the threshold leaves the station out.
// uses-cert: stamp GOLD 50A5-856C-9944-53C0
TEST(ScanFmThreshold, leavesOutAStationBelowTheStrength)
{
    EXPECT_EQ(listedWith({radio_test::kBelowEdgeRssi,
                          radio_test::kBandStrongSnr}),
              0U);
}

/// R3: one dB below the threshold leaves the station out.
// uses-cert: stamp GOLD 5777-0596-BB71-A3FE
TEST(ScanFmThreshold, leavesOutAStationBelowTheNoiseRatio)
{
    EXPECT_EQ(listedWith({radio_test::kBandStrongRssi,
                          radio_test::kBelowEdgeSnr}),
              0U);
}
