// uses-cert: stamp-file GOLD 6D86-921B-EC3C-F979
/// @file
/// The station of the board behind the gate of the network stack.

#include <gtest/gtest.h>

#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "boot_shell/gated_wifi_api.hpp"
#include "boot_shell/wifi_station.hpp"
#include "fake_esp_wifi_api.hpp"

namespace {

constexpr auto kAddress = "192.168.1.20";

/// The station over the gated seam; the driver would give an address.
// uses-cert: stamp GOLD 640F-42F5-5753-8584
class GatedStationTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 0803-8823-BDC5-80C3
    GatedStationTest()
    {
        driver.setAddress(kAddress);
        api.watch(stack);
    }

    boot_shell_test::FakeEspWifiApi driver;
    boot_shell::GatedWifiApi api{driver};
    boot::NetworkStackStatusCell stack;
    boot_shell::ScanTurn turn;
    boot_shell::WifiStation station{api, turn};
};

/// A source of the composition, as text.
// uses-cert: stamp GOLD 1C0E-D3CA-E045-8E8C
std::string sourceOf(const std::string& name)
{
    std::ifstream file(std::string(DIGIRADIO_MAIN_DIR) + "/" + name);
    return {std::istreambuf_iterator<char>(file), {}};
}

}  // namespace

// uses-cert: stamp GOLD 2753-CC9C-C965-F001
TEST_F(GatedStationTest, IpAddressAsksNothingWithStackDown)
{
    for (const auto down : {boot::NetworkStackStatus::Failed,
                            boot::NetworkStackStatus::Retrying}) {
        stack.set(down);
        EXPECT_EQ(station.ipAddress(), "");
    }
    EXPECT_EQ(driver.addressAsks, 0U);
}

// uses-cert: stamp GOLD 4537-5F3E-2930-0845
TEST_F(GatedStationTest, IsConnectedAsksNothingWithStackDown)
{
    for (const auto down : {boot::NetworkStackStatus::Failed,
                            boot::NetworkStackStatus::Retrying}) {
        stack.set(down);
        EXPECT_FALSE(station.isConnected());
    }
    EXPECT_EQ(driver.addressAsks, 0U);
}

// uses-cert: stamp GOLD B941-ED13-495D-5E75
TEST_F(GatedStationTest, IpAddressPassesThroughWithStackUp)
{
    EXPECT_EQ(station.ipAddress(), kAddress);
    EXPECT_EQ(driver.addressAsks, 1U);
}

// uses-cert: stamp GOLD 5263-D5AA-F72E-43D4
TEST_F(GatedStationTest, IsConnectedPassesThroughWithStackUp)
{
    EXPECT_TRUE(station.isConnected());
    EXPECT_EQ(driver.addressAsks, 1U);
}

// uses-cert: stamp GOLD E146-19DC-59E7-0E3C
TEST(GatedWifiApi, AsksNoAddressBeforeAStackIsWatched)
{
    boot_shell_test::FakeEspWifiApi driver;
    driver.setAddress(kAddress);
    const boot_shell::GatedWifiApi api{driver};

    EXPECT_EQ(api.ipAddress(), "");
    EXPECT_EQ(driver.addressAsks, 0U);
}

// uses-cert: stamp GOLD 4234-71F9-101E-143B
TEST(GatedWifiApi, TheOtherCallsReachTheDriver)
{
    boot_shell_test::FakeEspWifiApi driver;
    driver.state.failure = boot::JoinFailureCause::None;
    boot_shell::GatedWifiApi api{driver};

    EXPECT_TRUE(api.startStation());
    EXPECT_TRUE(api.setTxPowerQuarterDbm(1));
    EXPECT_TRUE(api.configure("home", "secret"));
    EXPECT_TRUE(api.join());
    EXPECT_EQ(api.joinFailure(), boot::JoinFailureCause::None);
    const std::vector<std::string> expected{"start", "power:1",
                                            "configure:home", "join"};
    EXPECT_EQ(driver.state.calls, expected);
}

/// The board builds its station over the gated seam and tells it the stack.
// uses-cert: stamp GOLD 7D2B-9D6D-C287-FCD9
TEST(GatedWifiApi, TheBoardGatesItsStation)
{
    EXPECT_NE(sourceOf("wiring.hpp").find("GatedWifiApi wifi{wifiDriver};"),
              std::string::npos);
    EXPECT_NE(sourceOf("wiring.cpp")
                  .find("radio.wifi.watch(maintenance.start.stackStatus);"),
              std::string::npos);
}
