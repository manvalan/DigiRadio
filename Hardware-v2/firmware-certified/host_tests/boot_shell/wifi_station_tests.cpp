// uses-cert: stamp-file GOLD C199-43C6-2181-6CBA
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
#include "boot/saved_credentials_join.hpp"
#include "boot/wifi_constants.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot_shell/scan_turn.hpp"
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

/// Number of entries of the call log that equal the given one.
// uses-cert: stamp GOLD E9D7-EC66-CBE7-4C8D
std::size_t countCalls(const std::vector<std::string>& calls,
                       const std::string& call)
{
    return static_cast<std::size_t>(
        std::count(calls.begin(), calls.end(), call));
}

/// Source that always holds the valid test credentials.
// uses-cert: stamp GOLD FB13-2088-E23B-499D
class ValidSource final : public boot::IWifiCredentialSource {
public:
    /// The valid test credentials.
    // uses-cert: stamp GOLD A396-F7D5-7A1E-7AC1
    [[nodiscard]] std::expected<boot::WifiCredentials, boot::CredError> read()
        const override
    {
        return validCredentials();
    }
};

/// Fixture: a station on the fake seam, with a connect that succeeds.
// uses-cert: stamp GOLD FB18-AF5E-F9B6-4BA7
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

    FakeEspWifiApi api_;
    boot_shell::ScanTurn turn_;
    boot_shell::WifiStation station_{api_, turn_};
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

// uses-cert: stamp GOLD E3AC-6C47-56C4-A458
TEST_F(WifiStationFixture, TheRadioPortStartsWithoutJoining)
{
    boot::IStationRadio& radio = station_;

    ASSERT_TRUE(radio.ensureStarted().has_value());

    const std::vector<std::string> expected{
        "start",
        "power:" + std::to_string(boot::kWifiTxPowerQuarterDbm)};
    EXPECT_EQ(api_.state.calls, expected);
}

/// The join that follows finds the radio started: no second start.
// uses-cert: stamp GOLD 9DE4-2711-6C4D-EBC3
TEST_F(WifiStationFixture, AJoinAfterTheRadioPortDoesNotStartAgain)
{
    boot::IStationRadio& radio = station_;
    ASSERT_TRUE(radio.ensureStarted().has_value());

    connectValid();

    EXPECT_EQ(countCalls(api_.state.calls, "start"), 1U);
}

// uses-cert: stamp GOLD 78EE-1DDA-1FC2-ADF3
TEST_F(WifiStationFixture, StationStartsOnlyOnce)
{
    connectValid();
    api_.setAddress(boot_shell_test::kTestAddress);
    station_.tick(at(Delay{0}));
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

/// A scan holds the radio: no join is asked, and the first tick that finds
/// the radio free joins, with no further wait.
// uses-cert: stamp GOLD 7FA1-DC48-7CF4-1F62
TEST_F(WifiStationFixture, ARetryWaitsForTheTurnOfTheRadio)
{
    connectValid();
    const Delay due = armRetries() + boot::kReconnectBaseDelay;
    ASSERT_TRUE(turn_.tryTake().has_value());

    station_.tick(at(due));
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 1U);

    turn_.release();
    station_.tick(at(due + Delay{1}));
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 2U);
}

/// A tick put off by a scan is not a failed attempt: the wait that follows
/// the join is the second of the backoff.
// uses-cert: stamp GOLD 14E5-6905-3344-7840
TEST_F(WifiStationFixture, APutOffRetryDoesNotGrowTheBackoff)
{
    connectValid();
    const Delay due = armRetries() + boot::kReconnectBaseDelay;
    ASSERT_TRUE(turn_.tryTake().has_value());
    station_.tick(at(due));
    station_.tick(at(due + Delay{1}));
    turn_.release();
    const Delay joined = due + Delay{2};
    station_.tick(at(joined));
    const Delay wait =
        boot::kReconnectBaseDelay * boot::kReconnectGrowthFactor;

    station_.tick(at(joined + wait - Delay{1}));
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 2U);

    station_.tick(at(joined + wait));
    EXPECT_EQ(countCalls(api_.state.calls, "join"),
              boot_shell_test::kJoinsAfterTwoRetries);
}

/// With the radio free the retry joins and gives the turn back at once,
/// also when the driver refuses the join.
// uses-cert: stamp GOLD C62C-0270-2B01-C400
TEST_F(WifiStationFixture, ARetryGivesTheTurnBackAfterTheJoin)
{
    connectValid();
    const Delay due = armRetries() + boot::kReconnectBaseDelay;
    api_.state.faults.join = boot_shell_test::kEspErrInvalidState;

    station_.tick(at(due));

    EXPECT_EQ(countCalls(api_.state.calls, "join"), 2U);
    EXPECT_TRUE(turn_.tryTake().has_value());
}

/// A scan holds the radio at the first join: nothing is refused and nothing
/// is sent, and the first tick that finds the radio free joins.
// uses-cert: stamp GOLD 109E-FE71-9F2F-764D
TEST_F(WifiStationFixture, AConnectWaitsForTheTurnOfTheRadio)
{
    ASSERT_TRUE(turn_.tryTake().has_value());

    connectValid();
    station_.tick(at(Delay{0}));
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 0U);

    turn_.release();
    station_.tick(at(Delay{1}));
    station_.tick(at(Delay{2}));
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 1U);
    EXPECT_EQ(api_.state.configuredSsid, boot_shell_test::kTestSsid);
    EXPECT_TRUE(turn_.tryTake().has_value());
}

/// With the radio free the first join is asked at once and the turn is given
/// back, also when the driver refuses it; the refusal is not asked again.
// uses-cert: stamp GOLD 279D-E821-382E-0FAC
TEST_F(WifiStationFixture, AConnectGivesTheTurnBackAfterTheJoin)
{
    api_.state.faults.join = boot_shell_test::kEspErrInvalidState;

    EXPECT_FALSE(station_.connect(validCredentials()).has_value());
    station_.tick(at(Delay{0}));

    EXPECT_EQ(countCalls(api_.state.calls, "join"), 1U);
    EXPECT_TRUE(turn_.tryTake().has_value());
}

/// A join put off and then refused by the driver stays due, and the radio is
/// given back each time.
// uses-cert: stamp GOLD 21AC-F9E3-CFB8-3B13
TEST_F(WifiStationFixture, APutOffJoinStaysDueUntilTheDriverTakesIt)
{
    ASSERT_TRUE(turn_.tryTake().has_value());
    connectValid();
    turn_.release();
    api_.state.faults.join = boot_shell_test::kEspErrInvalidState;
    station_.tick(at(Delay{0}));
    api_.state.faults.join = boot_shell::kEspOk;

    station_.tick(at(Delay{1}));
    station_.tick(at(Delay{2}));

    EXPECT_EQ(countCalls(api_.state.calls, "join"), 2U);
    EXPECT_TRUE(turn_.tryTake().has_value());
}

/// A save put off by a scan is dropped by a newer save made with the radio
/// free: the newer network is joined and the older one never comes back.
// uses-cert: stamp GOLD 6867-0519-9DDC-05F2
TEST_F(WifiStationFixture, ANewerConnectDropsTheJoinPutOff)
{
    ASSERT_TRUE(turn_.tryTake().has_value());
    connectValid();
    turn_.release();
    auto newer = boot::WifiCredentials::create(
        boot_shell_test::kNewerTestSsid, boot_shell_test::kTestPassphrase);
    ASSERT_TRUE(newer.has_value());

    ASSERT_TRUE(station_.connect(*newer).has_value());
    station_.tick(at(Delay{0}));
    station_.tick(at(Delay{1}));

    EXPECT_EQ(countCalls(api_.state.calls, "join"), 1U);
    EXPECT_EQ(api_.state.configuredSsid, boot_shell_test::kNewerTestSsid);
}

/// A save from the page while a scan runs is taken, not failed: the station
/// joins on its first tick with the radio free.
// uses-cert: stamp GOLD 6E6D-DDAE-22CE-C608
TEST_F(WifiStationFixture, ASavedJoinWaitsForTheTurnOfTheRadio)
{
    boot::CredentialRevisionCell revisions;
    const ValidSource source;
    boot::CredentialPresenceCell presence;
    boot::SavedCredentialsJoin rejoin{revisions, source, station_, presence};
    revisions.advance();
    ASSERT_TRUE(turn_.tryTake().has_value());

    rejoin.tick(at(Delay{0}));
    station_.tick(at(Delay{0}));
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 0U);
    EXPECT_EQ(presence.get(), boot::CredentialPresence::Present);

    turn_.release();
    rejoin.tick(at(Delay{1}));
    station_.tick(at(Delay{1}));
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 1U);
}
