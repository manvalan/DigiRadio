// uses-cert: stamp-file GOLD 6FE4-60B8-0795-9941
/// @file
/// Tests of WifiStation on the fake Wi-Fi seam: start, join, the reconnection
/// delays from ReconnectPolicy, and the link events.
#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "boot/boot_error.hpp"
#include "boot/reconnect_policy.hpp"
#include "boot/wifi_constants.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot_shell/wifi_station.hpp"
#include "fake_esp_wifi_api.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::BootError;
using boot_shell_test::FakeEspWifiApi;

/// Credentials built from the valid test values.
// uses-cert: stamp GOLD F133-3CD1-44DC-AC12
boot::WifiCredentials validCredentials()
{
    auto made = boot::WifiCredentials::create(boot_shell_test::kTestSsid,
                                              boot_shell_test::kTestPassphrase);
    return std::move(*made);
}

/// Call that the seam records when the reconnection waits the given delay.
// uses-cert: stamp GOLD 3B7B-4428-6DFB-93F5
std::string joinAfterCall(std::uint32_t delayMs)
{
    return "joinAfter:" + std::to_string(delayMs);
}

/// Number of entries of the call log that equal the given one.
// uses-cert: stamp GOLD E9D7-EC66-CBE7-4C8D
std::size_t countCalls(const std::vector<std::string>& calls,
                       const std::string& call)
{
    return static_cast<std::size_t>(
        std::count(calls.begin(), calls.end(), call));
}

/// Fixture: a station on the fake seam, with a connect that succeeds.
// uses-cert: stamp GOLD EAB7-A6DF-BB52-15F4
class WifiStationFixture : public ::testing::Test {
protected:
    /// Connects with the valid credentials and expects success.
    // uses-cert: stamp GOLD A6CE-38DB-00C9-2F7F
    void connectValid()
    {
        ASSERT_TRUE(station_.connect(validCredentials()).has_value());
    }

    FakeEspWifiApi api_;
    boot_shell::WifiStation station_{api_};
};

}  // namespace

// uses-cert: stamp GOLD 2009-7F75-3A33-DF87
TEST_F(WifiStationFixture, ConnectStartsConfiguresSubscribesThenJoins)
{
    connectValid();

    const std::vector<std::string> expected{
        "start",
        "power:" + std::to_string(boot::kWifiTxPowerQuarterDbm),
        std::string("configure:") + boot_shell_test::kTestSsid,
        "subscribe",
        "join"};
    EXPECT_EQ(api_.state.calls, expected);
}

// uses-cert: stamp GOLD 0BFF-E294-49C9-CED4
TEST_F(WifiStationFixture, ConnectPassesCredentialsAndTransmitPower)
{
    connectValid();

    EXPECT_EQ(api_.state.configuredSsid, boot_shell_test::kTestSsid);
    EXPECT_EQ(api_.state.configuredPassword,
              boot_shell_test::kTestPassphrase);
    EXPECT_EQ(api_.state.txQuarterDbm, boot::kWifiTxPowerQuarterDbm);
}

// uses-cert: stamp GOLD 0052-E07F-D770-90F2
TEST_F(WifiStationFixture, StationStartsOnlyOnce)
{
    connectValid();
    connectValid();

    EXPECT_EQ(countCalls(api_.state.calls, "start"), 1U);
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 2U);
}

// uses-cert: stamp GOLD 89FD-2669-87D3-92D9
TEST_F(WifiStationFixture, FailedStartIsConnectFailedAndNeverJoins)
{
    api_.state.faults.start = boot_shell_test::kEspErrInvalidState;

    const auto result = station_.connect(validCredentials());

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), BootError::ConnectFailed);
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 0U);
}

// uses-cert: stamp GOLD FF3D-986A-BA95-04BE
TEST_F(WifiStationFixture, FailedPowerSettingIsConnectFailed)
{
    api_.state.faults.power = boot_shell_test::kEspErrInvalidArg;

    const auto result = station_.connect(validCredentials());

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), BootError::ConnectFailed);
}

// uses-cert: stamp GOLD A6B9-3DCC-6C34-F33F
TEST_F(WifiStationFixture, FailedConfigureIsConnectFailed)
{
    api_.state.faults.configure = boot_shell_test::kEspErrInvalidArg;

    const auto result = station_.connect(validCredentials());

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), BootError::ConnectFailed);
}

// uses-cert: stamp GOLD D4E6-556E-9469-7023
TEST_F(WifiStationFixture, RefusedJoinIsConnectFailed)
{
    api_.state.faults.join = boot_shell_test::kEspErrInvalidState;

    const auto result = station_.connect(validCredentials());

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), BootError::ConnectFailed);
}

// uses-cert: stamp GOLD 9317-6046-6578-F861
TEST_F(WifiStationFixture, NotConnectedWithoutAnAddress)
{
    EXPECT_FALSE(station_.isConnected());
    EXPECT_TRUE(station_.ipAddress().empty());
}

// uses-cert: stamp GOLD 7E1E-6991-5D00-CFF7
TEST_F(WifiStationFixture, ConnectedOnceTheAddressIsObtained)
{
    connectValid();

    api_.raiseLinkUp(boot_shell_test::kTestAddress);

    EXPECT_TRUE(station_.isConnected());
    EXPECT_EQ(station_.ipAddress(), boot_shell_test::kTestAddress);
}

// uses-cert: stamp GOLD 4EAA-3C8C-5F53-5A50
TEST_F(WifiStationFixture, LinkLossRetriesAfterTheBaseDelay)
{
    connectValid();

    api_.raiseLinkDown();

    EXPECT_EQ(api_.state.calls.back(),
              joinAfterCall(boot::kReconnectBaseDelayMs));
}

// uses-cert: stamp GOLD EA81-D60A-9355-21AA
TEST_F(WifiStationFixture, RetryDelaysGrowAndStopAtTheCap)
{
    connectValid();
    std::uint32_t expected = boot::kReconnectBaseDelayMs;

    for (std::size_t step = 0; step < boot_shell_test::kBackoffSteps;
         ++step) {
        api_.raiseLinkDown();
        EXPECT_EQ(api_.state.calls.back(), joinAfterCall(expected));
        expected = std::min(expected * boot::kReconnectGrowthFactor,
                            boot::kReconnectMaxDelayMs);
    }
}

// uses-cert: stamp GOLD 6625-C3F3-79B0-7280
TEST_F(WifiStationFixture, LinkUpRestartsTheBackoff)
{
    connectValid();
    api_.raiseLinkDown();
    api_.raiseLinkDown();
    api_.raiseLinkUp(boot_shell_test::kTestAddress);

    api_.raiseLinkDown();

    EXPECT_EQ(api_.state.calls.back(),
              joinAfterCall(boot::kReconnectBaseDelayMs));
}
