// uses-cert: stamp-file GOLD 35FF-687D-C5D0-1914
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
// uses-cert: stamp GOLD 8477-4426-85CC-71E8
boot::WifiCredentials validCredentials()
{
    auto made = boot::WifiCredentials::create(boot_shell_test::kTestSsid,
                                              boot_shell_test::kTestPassphrase);
    return std::move(*made);
}

/// Number of entries of the call log that equal the given one.
// uses-cert: stamp GOLD 6D99-F39F-BAF2-A2EF
std::size_t countCalls(const std::vector<std::string>& calls,
                       const std::string& call)
{
    return static_cast<std::size_t>(
        std::count(calls.begin(), calls.end(), call));
}

/// Source that always holds the valid test credentials.
// uses-cert: stamp GOLD 0742-03B2-F34E-8D25
class ValidSource final : public boot::IWifiCredentialSource {
public:
    /// The valid test credentials.
    // uses-cert: stamp GOLD BF80-FC88-CF4C-732D
    [[nodiscard]] std::expected<boot::WifiCredentials, boot::CredError> read()
        const override
    {
        return validCredentials();
    }
};

/// Fixture: a station on the fake seam, with a connect that succeeds.
// uses-cert: stamp GOLD 68A7-678E-14AC-CB4E
class WifiStationFixture : public ::testing::Test {
protected:
    /// Connects with the valid credentials and expects success.
    // uses-cert: stamp GOLD D87C-A4EA-DE08-A56D
    void connectValid()
    {
        ASSERT_TRUE(station_.connect(validCredentials()).has_value());
    }

    /// Lets the grace of the first join pass with the link still down, so
    /// that the next tick arms the first retry. Returns the uptime at which
    /// that retry is armed.
    // uses-cert: stamp GOLD 7B47-E070-A177-0C46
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

// uses-cert: stamp GOLD 6782-A65A-2447-3FE8
TEST_F(WifiStationFixture, ConnectStartsConfiguresThenJoins)
{
    connectValid();

    const std::vector<std::string> expected{
        "start",
        "power:" + std::to_string(boot::kWifiTxPowerQuarterDbm),
        std::string("configure:") + boot_shell_test::kTestSsid, "join"};
    EXPECT_EQ(api_.state.calls, expected);
}

// uses-cert: stamp GOLD 1270-EFF1-20EE-42EF
TEST_F(WifiStationFixture, ConnectPassesCredentialsAndTransmitPower)
{
    connectValid();

    EXPECT_EQ(api_.state.configuredSsid, boot_shell_test::kTestSsid);
    EXPECT_EQ(api_.state.configuredPassword,
              boot_shell_test::kTestPassphrase);
    EXPECT_EQ(api_.state.txQuarterDbm, boot::kWifiTxPowerQuarterDbm);
}

// uses-cert: stamp GOLD DF4D-2F28-0842-CD77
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
// uses-cert: stamp GOLD BEAF-0B75-B22F-7671
TEST_F(WifiStationFixture, AJoinAfterTheRadioPortDoesNotStartAgain)
{
    boot::IStationRadio& radio = station_;
    ASSERT_TRUE(radio.ensureStarted().has_value());

    connectValid();

    EXPECT_EQ(countCalls(api_.state.calls, "start"), 1U);
}

// uses-cert: stamp GOLD 7199-7F69-C86B-626F
TEST_F(WifiStationFixture, StationStartsOnlyOnce)
{
    connectValid();
    api_.setAddress(boot_shell_test::kTestAddress);
    station_.tick(at(Delay{0}));
    connectValid();

    EXPECT_EQ(countCalls(api_.state.calls, "start"), 1U);
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 2U);
}

// uses-cert: stamp GOLD 5A8E-D826-30B7-2DB8
TEST_F(WifiStationFixture, FailedStartIsConnectFailedAndNeverJoins)
{
    api_.state.faults.start = boot_shell_test::kEspErrInvalidState;

    const auto result = station_.connect(validCredentials());

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), BootError::ConnectFailed);
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 0U);
}

// uses-cert: stamp GOLD 9B9F-FFB0-E96D-284F
TEST_F(WifiStationFixture, FailedPowerSettingIsConnectFailed)
{
    api_.state.faults.power = boot_shell_test::kEspErrInvalidArg;

    const auto result = station_.connect(validCredentials());

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), BootError::ConnectFailed);
}

// uses-cert: stamp GOLD ABA8-8691-7F80-AB96
TEST_F(WifiStationFixture, FailedConfigureIsConnectFailed)
{
    api_.state.faults.configure = boot_shell_test::kEspErrInvalidArg;

    const auto result = station_.connect(validCredentials());

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), BootError::ConnectFailed);
}

// uses-cert: stamp GOLD 2E7B-31C5-7AA8-DBD5
TEST_F(WifiStationFixture, RefusedJoinIsConnectFailed)
{
    api_.state.faults.join = boot_shell_test::kEspErrInvalidState;

    const auto result = station_.connect(validCredentials());

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), BootError::ConnectFailed);
}

// uses-cert: stamp GOLD B37A-1EEE-82DF-DC78
TEST_F(WifiStationFixture, NotConnectedWithoutAnAddress)
{
    EXPECT_FALSE(station_.isConnected());
    EXPECT_TRUE(station_.ipAddress().empty());
}

// uses-cert: stamp GOLD 8CB4-F1AE-0914-EEE1
TEST_F(WifiStationFixture, ConnectedOnceTheAddressIsObtained)
{
    connectValid();

    api_.setAddress(boot_shell_test::kTestAddress);

    EXPECT_TRUE(station_.isConnected());
    EXPECT_EQ(station_.ipAddress(), boot_shell_test::kTestAddress);
}

// uses-cert: stamp GOLD C7AF-886A-BF9B-B3BE
TEST_F(WifiStationFixture, TickBeforeConnectNeverJoins)
{
    station_.tick(at(Delay{0}));
    station_.tick(at(boot_shell_test::kFarFuture));

    EXPECT_EQ(countCalls(api_.state.calls, "join"), 0U);
}

// uses-cert: stamp GOLD 814E-43EA-723C-3373
TEST_F(WifiStationFixture, TickWhileConnectedNeverJoinsAgain)
{
    connectValid();
    api_.setAddress(boot_shell_test::kTestAddress);

    station_.tick(at(Delay{0}));
    station_.tick(at(boot_shell_test::kFarFuture));

    EXPECT_EQ(countCalls(api_.state.calls, "join"), 1U);
}

// uses-cert: stamp GOLD 92E7-0023-FF74-0521
TEST_F(WifiStationFixture, LinkLossRetriesAfterTheBaseDelay)
{
    connectValid();
    const Delay armed = armRetries();

    station_.tick(at(armed + boot::kReconnectBaseDelay - Delay{1}));
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 1U);

    station_.tick(at(armed + boot::kReconnectBaseDelay));
    EXPECT_EQ(countCalls(api_.state.calls, "join"), 2U);
}

// uses-cert: stamp GOLD C878-05E4-DAF7-BEB4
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

// uses-cert: stamp GOLD D6B9-926B-4E2A-C036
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

// uses-cert: stamp GOLD 428A-F1CB-F4D9-9C30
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

// uses-cert: stamp GOLD F52B-565F-EB41-2CCD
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

// uses-cert: stamp GOLD D284-E743-ACF8-AAB9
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

// uses-cert: stamp GOLD D816-8D2E-8101-484A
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
// uses-cert: stamp GOLD 9034-FAA3-A6C0-6C03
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
// uses-cert: stamp GOLD 5DEA-75B8-C680-E880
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
// uses-cert: stamp GOLD 5E8B-87F4-D7C6-C2C9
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
// uses-cert: stamp GOLD 71EC-359E-B435-7D7C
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
// uses-cert: stamp GOLD 56B7-DB81-AC0F-99FE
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
// uses-cert: stamp GOLD 16E6-08AF-E901-CC1A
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
// uses-cert: stamp GOLD B453-2235-75E5-3422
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
// uses-cert: stamp GOLD 5FED-ED4A-8EEE-FB43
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
