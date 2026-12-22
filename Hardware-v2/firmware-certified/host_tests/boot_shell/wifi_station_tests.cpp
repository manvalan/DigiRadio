// uses-cert: stamp-file GOLD 7DFF-2C40-11B0-8D82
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
#include "boot/credential_chooser.hpp"
#include "boot/reconnect_policy.hpp"
#include "boot/wifi_constants.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot/wifi_status.hpp"
#include "boot_shell/wifi_station.hpp"
#include "fake_esp_wifi_api.hpp"
#include "shell_test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// A duration of the station.
using Delay = core::Delay<core::ms>;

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

/// Store that always holds the network of the given name.
// uses-cert: stamp GOLD 50F7-9790-B9C5-507D
class NamedSource final : public boot::IWifiCredentialSource {
public:
    /// Holds the network of the given name.
    // uses-cert: stamp GOLD 6F70-200E-85F6-B3B6
    explicit NamedSource(const char* ssid) : ssid_(ssid) {}

    /// The stored credentials.
    // uses-cert: stamp GOLD 3123-D08C-72BD-FB3C
    std::expected<boot::WifiCredentials, boot::CredError> read()
        const override
    {
        return boot::WifiCredentials::create(
            ssid_, boot_shell_test::kTestPassphrase);
    }


    /// The network is renamed, as by a save of new credentials.
    // uses-cert: stamp GOLD 6DBB-099F-3143-A43B
    void rename(const char* ssid) { ssid_ = ssid; }

private:
    const char* ssid_;
};

/// Number of entries of the call log that equal the given one.
// uses-cert: stamp GOLD E9D7-EC66-CBE7-4C8D
std::size_t countCalls(const std::vector<std::string>& calls,
                       const std::string& call)
{
    return static_cast<std::size_t>(
        std::count(calls.begin(), calls.end(), call));
}

/// Fixture: a station on the fake seam, with a connect that succeeds.
// uses-cert: stamp GOLD 6996-7B35-2F27-F27B
class WifiStationFixture : public ::testing::Test {
protected:
    /// Connects with the valid credentials and expects success.
    // uses-cert: stamp GOLD A6CE-38DB-00C9-2F7F
    void connectValid()
    {
        ASSERT_TRUE(station_.connect(validCredentials()).has_value());
    }

    /// Lets the grace of the first join pass with the link still down, so
    /// that the next tick arms the first retry. Returns the uptime at which
    /// that retry is armed.
    // uses-cert: stamp GOLD 1862-F3A7-A304-F9BC
    core::Delay<core::ms> armRetries()
    {
        station_.tick(at(core::Delay<core::ms>{0}));
        station_.tick(at(boot::kWifiFirstJoinGrace));
        return boot::kWifiFirstJoinGrace;
    }

    /// New production credentials are saved.
    // uses-cert: stamp GOLD B3DF-DE0A-BD5C-E91C
    void saveNewNetwork()
    {
        production_.rename(boot_shell_test::kNewTestSsid);
        revisions_.advance();
    }

    /// Ticks once per sample period, from the start to the given uptime.
    // uses-cert: stamp GOLD 99ED-4391-C148-9B0F
    void tickThrough(Delay from, Delay to)
    {
        for (Delay now = from; now <= to;
             now = now + boot_shell_test::kStationSample) {
            station_.tick(at(now));
        }
    }

    FakeEspWifiApi api_;
    NamedSource production_{boot_shell_test::kTestSsid};
    NamedSource safe_{boot_shell_test::kSafeTestSsid};
    boot::CredentialRevisionCell revisions_;
    boot::CredentialChooser chooser_{production_, safe_, revisions_};
    boot::WifiStatusCell status_;
    boot_shell::WifiStation station_{api_, chooser_, status_};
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

// uses-cert: stamp GOLD 9B51-04E1-C8CB-6A84
TEST_F(WifiStationFixture, TickBeforeConnectNeverJoins)
{
    station_.tick(at(Delay{0}));
    station_.tick(at(boot_shell_test::kFarFuture));

    EXPECT_EQ(countCalls(api_.state.calls, "join"), 0U);
}

// uses-cert: stamp GOLD 9B2F-E177-00ED-E74F
TEST_F(WifiStationFixture, TickWhileConnectedNeverJoinsAgain)
{
    connectValid();
    api_.setAddress(boot_shell_test::kTestAddress);

    station_.tick(at(Delay{0}));
    station_.tick(at(boot_shell_test::kFarFuture));

    EXPECT_EQ(countCalls(api_.state.calls, "join"), 1U);
}

// uses-cert: stamp GOLD 43FC-BE3A-44A3-58E0
TEST_F(WifiStationFixture, LinkLossRetriesAfterTheBaseDelay)
{
    connectValid();
    const Delay armed = armRetries();

    station_.tick(at(armed + boot::kReconnectBaseDelay - Delay{1}));
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 1U);

    station_.tick(at(armed + boot::kReconnectBaseDelay));
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 2U);
}

// uses-cert: stamp GOLD 7660-2203-3AE6-59C3
TEST_F(WifiStationFixture, RetryDelaysGrowAndStopAtTheCap)
{
    connectValid();
    Delay now = armRetries();
    Delay wait = boot::kReconnectBaseDelay;

    for (std::size_t step = 0; step < boot_shell_test::kBackoffSteps;
         ++step) {
        station_.tick(at(now + wait - Delay{1}));
        EXPECT_EQ(countCalls(api_.state.calls, "join"), step + 1);
        now = now + wait;
        station_.tick(at(now));
        EXPECT_EQ(countCalls(api_.state.calls, "join"), step + 2);
        wait = std::min(wait * boot::kReconnectGrowthFactor,
                        boot::kReconnectMaxDelay);
    }
}

// uses-cert: stamp GOLD 0314-B25A-6D33-FD03
TEST_F(WifiStationFixture, LinkUpRestartsTheBackoff)
{
    connectValid();
    const Delay armed = armRetries();
    station_.tick(at(armed + boot::kReconnectBaseDelay));
    api_.setAddress(boot_shell_test::kTestAddress);
    station_.tick(at(boot_shell_test::kFarFuture));
    api_.clearAddress();
    const Delay lost = boot_shell_test::kFarFuture + Delay{1};
    station_.tick(at(lost));
    const std::size_t before = countCalls(api_.state.calls, "join");

    station_.tick(at(lost + boot::kReconnectBaseDelay - Delay{1}));
    EXPECT_EQ(countCalls(api_.state.calls, "join"), before);

    station_.tick(at(lost + boot::kReconnectBaseDelay));
    EXPECT_EQ(countCalls(api_.state.calls, "join"), before + 1);
}

// uses-cert: stamp GOLD EBE9-0F19-5B44-A068
TEST_F(WifiStationFixture, RetryWaitHoldsPastThirtyTwoBits)
{
    connectValid();
    const Delay start =
        boot_shell_test::kThirtyTwoBitRange - boot_shell_test::kWrapMargin;
    const Delay armed = start + boot::kWifiFirstJoinGrace;
    const Delay due = armed + boot::kReconnectBaseDelay;
    ASSERT_GT(armed, boot_shell_test::kThirtyTwoBitRange);

    station_.tick(at(start));
    station_.tick(at(armed));
    station_.tick(at(due - Delay{1}));
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 1U);

    station_.tick(at(due));
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 2U);
}

// uses-cert: stamp GOLD 6D85-2DBB-46A8-07DE
TEST_F(WifiStationFixture, RefusedRetryJoinIsTriedAgainAtTheNextDelay)
{
    connectValid();
    api_.state.faults.join = boot_shell_test::kEspErrInvalidState;
    const Delay armed = armRetries();

    station_.tick(at(armed + boot::kReconnectBaseDelay));
    station_.tick(at(armed + boot::kReconnectBaseDelay +
                  boot::kReconnectBaseDelay * boot::kReconnectGrowthFactor));

    EXPECT_EQ(countCalls(api_.state.calls, "join"),
              boot_shell_test::kJoinsAfterTwoRetries);
}

// uses-cert: stamp GOLD 32D3-436E-24FE-3FF4
TEST_F(WifiStationFixture, NoRetryIsCountedDuringTheFirstJoinGrace)
{
    connectValid();

    station_.tick(at(Delay{0}));
    station_.tick(at(boot::kWifiFirstJoinGrace - Delay{1}));
    station_.tick(at(boot::kWifiFirstJoinGrace));
    station_.tick(at(boot::kWifiFirstJoinGrace + boot::kReconnectBaseDelay -
                  Delay{1}));

    EXPECT_EQ(countCalls(api_.state.calls, "join"), 1U);
}

// uses-cert: stamp GOLD FD28-4BA0-917C-E99B
TEST_F(WifiStationFixture, ALinkLostAfterTheFirstJoinIsRetriedWithoutGrace)
{
    connectValid();
    station_.tick(at(Delay{0}));
    api_.setAddress(boot_shell_test::kTestAddress);
    station_.tick(at(Delay{1}));
    api_.clearAddress();
    station_.tick(at(Delay{2}));

    station_.tick(at(Delay{2} + boot::kReconnectBaseDelay));

    EXPECT_EQ(countCalls(api_.state.calls, "join"), 2U);
}

// uses-cert: stamp GOLD 01D2-FA01-F2A7-C9E8
TEST_F(WifiStationFixture, FiveFailedJoinsGiveTheDriverTheSafeCredentials)
{
    connectValid();
    const Delay due = boot_shell_test::kFirstStoreSwitch;

    tickThrough(Delay{0}, due - boot_shell_test::kStationSample);
    EXPECT_EQ(api_.state.configuredSsid, boot_shell_test::kTestSsid);
    EXPECT_EQ(countCalls(api_.state.calls, "join"),
              boot::kCredentialSwitchAfterFailures);

    station_.tick(at(due));

    EXPECT_EQ(api_.state.configuredSsid, boot_shell_test::kSafeTestSsid);
    EXPECT_EQ(api_.state.calls.back(), "join");
    EXPECT_EQ(status_.read().origin, boot::CredentialOrigin::Safe);
}

// uses-cert: stamp GOLD 70EA-2695-2A04-7354
TEST_F(WifiStationFixture, FiveMoreFailedJoinsGoBackToProduction)
{
    connectValid();
    const Delay back = boot_shell_test::kFirstStoreSwitch +
                       boot::kReconnectMaxDelay *
                           boot::kCredentialSwitchAfterFailures;

    tickThrough(Delay{0}, back - boot_shell_test::kStationSample);
    EXPECT_EQ(api_.state.configuredSsid, boot_shell_test::kSafeTestSsid);

    station_.tick(at(back));

    EXPECT_EQ(api_.state.configuredSsid, boot_shell_test::kTestSsid);
    EXPECT_EQ(status_.read().origin, boot::CredentialOrigin::Production);
}

// uses-cert: stamp GOLD 4B13-B9CB-8641-1EC6
TEST_F(WifiStationFixture, AFailedConfigureIsRetriedBeforeAnyJoin)
{
    connectValid();
    const Delay due = boot_shell_test::kFirstStoreSwitch;
    tickThrough(Delay{0}, due - boot_shell_test::kStationSample);
    api_.state.faults.configure = boot_shell_test::kEspErrInvalidState;
    const std::size_t joins = countCalls(api_.state.calls, "join");
    station_.tick(at(due));
    EXPECT_EQ(countCalls(api_.state.calls, "join"), joins);

    api_.state.faults.configure = boot_shell::kEspOk;
    station_.tick(at(due + boot::kReconnectMaxDelay));

    EXPECT_EQ(api_.state.configuredSsid, boot_shell_test::kSafeTestSsid);
    EXPECT_EQ(countCalls(api_.state.calls, "join"), joins + 1);
}

// uses-cert: stamp GOLD 498D-5915-0530-1839
TEST_F(WifiStationFixture, AJoinThatSucceedsKeepsTheStore)
{
    connectValid();
    tickThrough(Delay{0}, boot_shell_test::kFirstStoreSwitch);
    api_.setAddress(boot_shell_test::kTestAddress);
    const Delay joined =
        boot_shell_test::kFirstStoreSwitch + boot_shell_test::kStationSample;
    station_.tick(at(joined));
    api_.clearAddress();

    tickThrough(joined + boot_shell_test::kStationSample,
                joined + boot::kReconnectMaxDelay);

    EXPECT_EQ(api_.state.configuredSsid, boot_shell_test::kSafeTestSsid);
}

// uses-cert: stamp GOLD 6222-2825-F9DF-A950
TEST_F(WifiStationFixture, NewCredentialsReachTheDriverAtTheNextRetry)
{
    connectValid();
    const Delay armed = armRetries();

    saveNewNetwork();
    station_.tick(at(armed + boot::kReconnectBaseDelay));

    EXPECT_EQ(api_.state.configuredSsid, boot_shell_test::kNewTestSsid);
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 2U);
}

// uses-cert: stamp GOLD ABC4-2D24-3A16-5D7D
TEST_F(WifiStationFixture, NewCredentialsLeaveAWorkingLinkAlone)
{
    connectValid();
    api_.setAddress(boot_shell_test::kTestAddress);
    station_.tick(at(Delay{0}));
    saveNewNetwork();
    station_.tick(at(boot_shell_test::kStationSample));
    EXPECT_EQ(api_.state.configuredSsid, boot_shell_test::kTestSsid);

    api_.clearAddress();
    const Delay lost = boot_shell_test::kStationSample * 2;
    station_.tick(at(lost));
    station_.tick(at(lost + boot::kReconnectBaseDelay));

    EXPECT_EQ(api_.state.configuredSsid, boot_shell_test::kNewTestSsid);
}

// uses-cert: stamp GOLD 4CD0-87B8-FCCD-90C1
TEST_F(WifiStationFixture, AJoinWithTheOldCredentialsDoesNotCount)
{
    connectValid();
    saveNewNetwork();
    const Delay due = boot_shell_test::kFirstStoreSwitch;

    tickThrough(Delay{0}, due);
    EXPECT_EQ(api_.state.configuredSsid, boot_shell_test::kNewTestSsid);

    tickThrough(due + boot_shell_test::kStationSample,
                due + boot::kReconnectMaxDelay);
    EXPECT_EQ(api_.state.configuredSsid, boot_shell_test::kSafeTestSsid);
}
