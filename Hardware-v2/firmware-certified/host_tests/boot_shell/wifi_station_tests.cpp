// uses-cert: stamp-file GOLD 40FB-CF10-DD00-134C
/// @file
/// Tests of WifiStation on the fake Wi-Fi seam: start, join, and the
/// reconnection sampled at each tick with the delays of ReconnectPolicy.
#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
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

// uses-cert: stamp GOLD 70AB-4618-2DBA-7B99
TEST_F(WifiStationFixture, ConnectStartsConfiguresThenJoins)
{
    connectValid();

    const std::vector<std::string> expected{
        "start",
        "power:" + std::to_string(boot::kWifiTxPowerQuarterDbm),
        std::string("configure:") + boot_shell_test::kTestSsid, "join"};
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

// uses-cert: stamp GOLD 9E93-3F75-8A3A-DA97
TEST_F(WifiStationFixture, ConnectedOnceTheAddressIsObtained)
{
    connectValid();

    api_.setAddress(boot_shell_test::kTestAddress);

    EXPECT_TRUE(station_.isConnected());
    EXPECT_EQ(station_.ipAddress(), boot_shell_test::kTestAddress);
}

// uses-cert: stamp GOLD 33F7-D1E7-D093-101D
TEST_F(WifiStationFixture, TickBeforeConnectNeverJoins)
{
    station_.tick(0);
    station_.tick(boot_shell_test::kFarFutureMs);

    EXPECT_EQ(countCalls(api_.state.calls, "join"), 0U);
}

// uses-cert: stamp GOLD C167-601C-8951-75C6
TEST_F(WifiStationFixture, TickWhileConnectedNeverJoinsAgain)
{
    connectValid();
    api_.setAddress(boot_shell_test::kTestAddress);

    station_.tick(0);
    station_.tick(boot_shell_test::kFarFutureMs);

    EXPECT_EQ(countCalls(api_.state.calls, "join"), 1U);
}

// uses-cert: stamp GOLD C1D9-ADD2-78F9-F7CB
TEST_F(WifiStationFixture, LinkLossRetriesAfterTheBaseDelay)
{
    connectValid();

    station_.tick(0);
    station_.tick(boot::kReconnectBaseDelayMs - 1);
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 1U);

    station_.tick(boot::kReconnectBaseDelayMs);
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 2U);
}

// uses-cert: stamp GOLD C7B3-DEA3-FE69-1C6C
TEST_F(WifiStationFixture, RetryDelaysGrowAndStopAtTheCap)
{
    connectValid();
    station_.tick(0);
    std::uint32_t now = 0;
    std::uint32_t wait = boot::kReconnectBaseDelayMs;

    for (std::size_t step = 0; step < boot_shell_test::kBackoffSteps;
         ++step) {
        station_.tick(now + wait - 1);
        EXPECT_EQ(countCalls(api_.state.calls, "join"), step + 1);
        now += wait;
        station_.tick(now);
        EXPECT_EQ(countCalls(api_.state.calls, "join"), step + 2);
        wait = std::min(wait * boot::kReconnectGrowthFactor,
                        boot::kReconnectMaxDelayMs);
    }
}

// uses-cert: stamp GOLD 0CD9-69A0-5F71-C09D
TEST_F(WifiStationFixture, LinkUpRestartsTheBackoff)
{
    connectValid();
    station_.tick(0);
    station_.tick(boot::kReconnectBaseDelayMs);
    api_.setAddress(boot_shell_test::kTestAddress);
    station_.tick(boot_shell_test::kFarFutureMs);
    api_.clearAddress();
    const std::uint32_t lost = boot_shell_test::kFarFutureMs + 1;
    station_.tick(lost);
    const std::size_t before = countCalls(api_.state.calls, "join");

    station_.tick(lost + boot::kReconnectBaseDelayMs - 1);
    EXPECT_EQ(countCalls(api_.state.calls, "join"), before);

    station_.tick(lost + boot::kReconnectBaseDelayMs);
    EXPECT_EQ(countCalls(api_.state.calls, "join"), before + 1);
}

// uses-cert: stamp GOLD FE53-4A4D-3FFD-0FBB
TEST_F(WifiStationFixture, RetryWaitSurvivesTheUptimeWrap)
{
    connectValid();
    const std::uint32_t start = std::numeric_limits<std::uint32_t>::max() -
                                boot_shell_test::kWrapMarginMs;
    const std::uint32_t due = start + boot::kReconnectBaseDelayMs;

    station_.tick(start);
    station_.tick(std::numeric_limits<std::uint32_t>::max());
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 1U);

    station_.tick(due);
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 2U);
}

// uses-cert: stamp GOLD 3161-F5DB-61DC-B095
TEST_F(WifiStationFixture, RefusedRetryJoinIsTriedAgainAtTheNextDelay)
{
    connectValid();
    api_.state.faults.join = boot_shell_test::kEspErrInvalidState;
    station_.tick(0);

    station_.tick(boot::kReconnectBaseDelayMs);
    station_.tick(boot::kReconnectBaseDelayMs +
                  boot::kReconnectBaseDelayMs * boot::kReconnectGrowthFactor);

    EXPECT_EQ(countCalls(api_.state.calls, "join"),
              boot_shell_test::kJoinsAfterTwoRetries);
}
