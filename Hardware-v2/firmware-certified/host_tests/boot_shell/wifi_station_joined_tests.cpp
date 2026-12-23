// uses-cert: stamp-file GOLD 8AB9-BEBA-E6E5-A715
/// @file
/// Tests of the network the station reports as joined.
#include <gtest/gtest.h>

#include "boot_shell/scan_turn.hpp"
#include "boot_shell/wifi_station.hpp"
#include "fake_esp_wifi_api.hpp"
#include "shell_test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

constexpr core::Delay<core::ms> kStart{0};

/// A station on the fake seam.
// uses-cert: stamp GOLD 4452-A371-37F9-8DF1
class WifiStationJoinedFixture : public ::testing::Test {
protected:
    /// Connects with the valid test credentials; true when accepted.
    // uses-cert: stamp GOLD C7F5-5926-B801-1C93
    bool connect()
    {
        return station_
            .connect(*boot::WifiCredentials::create(
                boot_shell_test::kTestSsid,
                boot_shell_test::kTestPassphrase))
            .has_value();
    }

    boot_shell_test::FakeEspWifiApi api_;
    boot_shell::ScanTurn turn_;
    boot_shell::WifiStation station_{api_, turn_};
};

}  // namespace

// uses-cert: stamp GOLD 1ED7-CC18-37A1-B0A5
TEST_F(WifiStationJoinedFixture, AnAcceptedJoinKeepsItsNetwork)
{
    EXPECT_FALSE(station_.joined().credentials().has_value());

    ASSERT_TRUE(connect());

    ASSERT_TRUE(station_.joined().credentials().has_value());
    EXPECT_EQ(station_.joined().credentials()->ssid(),
              boot_shell_test::kTestSsid);
}

// uses-cert: stamp GOLD 051C-D337-BFCB-05AE
TEST_F(WifiStationJoinedFixture, ARefusedConfigureForgetsTheNetwork)
{
    ASSERT_TRUE(connect());
    api_.state.faults.configure = boot_shell_test::kEspErrInvalidArg;

    ASSERT_FALSE(connect());

    EXPECT_FALSE(station_.joined().credentials().has_value());
}

// uses-cert: stamp GOLD 8D6A-D103-73BB-9769
TEST_F(WifiStationJoinedFixture, ARefusedJoinForgetsTheNetwork)
{
    ASSERT_TRUE(connect());
    api_.state.faults.join = boot_shell_test::kEspErrInvalidState;

    ASSERT_FALSE(connect());

    EXPECT_FALSE(station_.joined().credentials().has_value());
}

/// A scan holds the radio: the join is kept only when it is really made.
// uses-cert: stamp GOLD FC84-7459-5C87-2EE9
TEST_F(WifiStationJoinedFixture, AJoinPutOffIsKeptOnlyOnceMade)
{
    ASSERT_TRUE(connect());
    ASSERT_TRUE(turn_.tryTake());

    ASSERT_TRUE(connect());
    station_.tick(at(kStart));
    EXPECT_FALSE(station_.joined().credentials().has_value());

    turn_.release();
    station_.tick(at(kStart));
    EXPECT_TRUE(station_.joined().credentials().has_value());
}
