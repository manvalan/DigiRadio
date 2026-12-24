// uses-cert: stamp-file GOLD C350-6606-F05B-396B
/// @file
/// Tests of the network the station reports as joined.
#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include "boot/wifi_constants.hpp"
#include "boot_shell/scan_turn.hpp"
#include "boot_shell/wifi_station.hpp"
#include "fake_esp_wifi_api.hpp"
#include "shell_test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

constexpr core::Delay<core::ms> kStart{0};

/// Number of entries of the call log that ask for new settings.
// uses-cert: stamp GOLD 52F7-99D2-C364-333D
std::size_t countConfigures(const std::vector<std::string>& calls)
{
    return static_cast<std::size_t>(std::count_if(
        calls.begin(), calls.end(), [](const std::string& call) {
            return call.starts_with("configure:");
        }));
}

/// A station on the fake seam.
// uses-cert: stamp GOLD EE53-E3C2-18F6-A3F2
class WifiStationJoinedFixture : public ::testing::Test {
protected:
    /// Connects to the network with the test passphrase; true when accepted.
    // uses-cert: stamp GOLD E3A6-D9AF-B45F-EAF8
    bool connect(const char* ssid = boot_shell_test::kTestSsid)
    {
        return station_
            .connect(*boot::WifiCredentials::create(
                ssid, boot_shell_test::kTestPassphrase))
            .has_value();
    }

    /// The address arrives and a tick sees it: the join is over.
    // uses-cert: stamp GOLD D85B-3273-519B-61CE
    void linkUp()
    {
        api_.setAddress(boot_shell_test::kTestAddress);
        station_.tick(at(kStart));
    }

    /// Name of the recorded network, empty when there is none.
    // uses-cert: stamp GOLD 9DC1-C087-74D2-68C9
    std::string recorded() const
    {
        const auto& network = station_.joined().credentials();
        return network ? std::string(network->ssid()) : std::string();
    }

    boot_shell_test::FakeEspWifiApi api_;
    boot_shell::ScanTurn turn_;
    boot_shell::WifiStation station_{api_, turn_};
};

/// The tests of the record, under the name the plan gives them.
using WifiStationTest = WifiStationJoinedFixture;

}  // namespace

// uses-cert: stamp GOLD A5D4-FBB2-2A12-8C93
TEST_F(WifiStationTest, AnAcceptedJoinKeepsItsNetwork)
{
    EXPECT_FALSE(station_.joined().credentials().has_value());

    ASSERT_TRUE(connect());

    EXPECT_EQ(recorded(), boot_shell_test::kTestSsid);
}

/// The driver kept the settings it had, so the record keeps their network.
// uses-cert: stamp GOLD F125-8917-8C55-D57D
TEST_F(WifiStationTest, ARefusedConfigureKeepsTheAcceptedNetwork)
{
    ASSERT_TRUE(connect());
    linkUp();
    api_.state.faults.configure = boot_shell_test::kEspErrWifiState;

    ASSERT_FALSE(connect(boot_shell_test::kNewerTestSsid));

    EXPECT_EQ(recorded(), boot_shell_test::kTestSsid);
}

/// The driver holds the new settings but does not join with them.
// uses-cert: stamp GOLD 2B1E-579D-8049-D412
TEST_F(WifiStationTest, AConfiguredButRefusedJoinForgetsTheNetwork)
{
    ASSERT_TRUE(connect());
    linkUp();
    api_.state.faults.join = boot_shell_test::kEspErrInvalidState;

    ASSERT_FALSE(connect(boot_shell_test::kNewerTestSsid));

    EXPECT_FALSE(station_.joined().credentials().has_value());
}

/// No settings are changed under a join in flight; the newer network is
/// joined once the flight is over, here at the end of the grace.
// uses-cert: stamp GOLD 6846-EA7B-DB6B-82A2
TEST_F(WifiStationTest, AConnectDuringTheFirstJoinWaitsForIt)
{
    ASSERT_TRUE(connect());
    station_.tick(at(kStart));

    ASSERT_TRUE(connect(boot_shell_test::kNewerTestSsid));
    station_.tick(at(kStart));
    EXPECT_EQ(countConfigures(api_.state.calls), 1U);
    EXPECT_EQ(recorded(), boot_shell_test::kTestSsid);

    station_.tick(at(boot::kWifiFirstJoinGrace));
    station_.tick(at(boot::kWifiFirstJoinGrace));
    EXPECT_EQ(countConfigures(api_.state.calls), 2U);
    EXPECT_EQ(recorded(), boot_shell_test::kNewerTestSsid);
}

// uses-cert: stamp GOLD B7EE-BEBA-B063-134A
TEST_F(WifiStationTest, TheSameNetworkDuringTheJoinIsNotJoinedAgain)
{
    ASSERT_TRUE(connect());
    const auto generation = station_.joined().generation();

    ASSERT_TRUE(connect());
    linkUp();
    station_.tick(at(kStart));

    EXPECT_EQ(countConfigures(api_.state.calls), 1U);
    EXPECT_EQ(station_.joined().generation(), generation);
    EXPECT_EQ(recorded(), boot_shell_test::kTestSsid);
}

/// The last connect wins: the network waiting for the flight is dropped.
// uses-cert: stamp GOLD 491F-AE23-71AA-A08E
TEST_F(WifiStationTest, TheNetworkInFlightAskedAgainDropsTheOneWaiting)
{
    ASSERT_TRUE(connect());
    ASSERT_TRUE(connect(boot_shell_test::kNewerTestSsid));

    ASSERT_TRUE(connect());
    linkUp();
    station_.tick(at(kStart));

    EXPECT_EQ(countConfigures(api_.state.calls), 1U);
}

/// A scan holds the radio: the join is kept only when it is really made.
// uses-cert: stamp GOLD D956-32E2-BB0D-403F
TEST_F(WifiStationTest, AJoinPutOffIsKeptOnlyOnceMade)
{
    ASSERT_TRUE(turn_.tryTake());

    ASSERT_TRUE(connect());
    station_.tick(at(kStart));
    EXPECT_FALSE(station_.joined().credentials().has_value());

    turn_.release();
    station_.tick(at(kStart));
    EXPECT_TRUE(station_.joined().credentials().has_value());
}
