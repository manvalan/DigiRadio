// uses-cert: stamp-file GOLD 842F-3A66-AF60-5B38
/// @file
/// The start of board one: a save from the app arrives while the first join
/// is in flight, and the safe copy must still settle. The station, the rejoin
/// and the job are the real ones, over a fake driver and fake namespaces.
#include <gtest/gtest.h>

#include <string>

#include "../boot_core/mirror_fakes.hpp"
#include "../boot_core/test_constants.hpp"
#include "../instant_at.hpp"
#include "boot/safe_network_mirror_job.hpp"
#include "boot/saved_credentials_join.hpp"
#include "boot_shell/idf_linked_network.hpp"
#include "boot_shell/scan_turn.hpp"
#include "boot_shell/wifi_station.hpp"
#include "fake_esp_ap_record_api.hpp"
#include "fake_esp_wifi_api.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::MirrorOutcome;
using test_time::at;
using Delay = core::Delay<core::ms>;

/// The password the user saves for the network the board is on.
constexpr char kNewPassphrase[] = "fake-new-pass-for-tests";

/// A fake network with this name.
// uses-cert: stamp GOLD 6CA4-E5BC-B0E7-7890
boot::WifiCredentials network(const char* ssid)
{
    return *boot::WifiCredentials::create(ssid,
                                          boot_shell_test::kTestPassphrase);
}

/// The station of the board over the fake driver.
// uses-cert: stamp GOLD A494-1101-8F46-B571
struct StationRig {
    boot_shell_test::FakeEspWifiApi api;
    boot_shell::ScanTurn turn;
    boot_shell::WifiStation station{api, turn};
    boot_shell_test::FakeEspApRecordApi record;
    boot_shell::IdfLinkedNetwork linked{record};
};

/// The two Wi-Fi namespaces and the update state.
// uses-cert: stamp GOLD 108D-F81A-A51C-6B76
struct Namespaces {
    boot_test::SafeFake prod;
    boot_test::SafeFake safe;
    boot_test::UpdateFake update;
};

/// What the tasks publish to each other.
// uses-cert: stamp GOLD 64A2-9031-264E-FE0E
struct Cells {
    boot::CredentialRevisionCell revisions;
    boot::CredentialPresenceCell presence;
    boot::MirrorStatusCell status;
};

/// The Wi-Fi task of the board, with the safe network already stored.
// uses-cert: stamp GOLD BF9D-AF58-D9CB-D506
class SafeCopyRaceTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 68AB-1510-AEEF-80A4
    SafeCopyRaceTest()
    {
        stores_.safe.state.stored = network(boot_shell_test::kTestSsid);
    }

    /// One round of the task, at this distance from the boot.
    // uses-cert: stamp GOLD AB65-3C61-C4DB-7FDC
    void tickAt(Delay sinceBoot)
    {
        wifi_.station.tick(at(sinceBoot));
        rejoin_.tick(at(sinceBoot));
        job_.tick(at(sinceBoot));
    }

    /// The boot joins the safe network; the production one is saved while
    /// that join is in flight, and the driver refuses new settings until the
    /// address arrives. Then the link holds for the settle time.
    // uses-cert: stamp GOLD 940C-0AD7-67C9-CB8F
    void startAndSave(const char* prodSsid)
    {
        stores_.prod.state.stored = network(prodSsid);
        ASSERT_TRUE(
            wifi_.station.connect(*stores_.safe.state.stored).has_value());
        tickAt(Delay{0});
        wifi_.api.state.faults.configure = boot_shell_test::kEspErrWifiState;
        cells_.revisions.advance();
        tickAt(Delay{1});
        wifi_.record.associate(prodSsid);
        arriveAndSettle();
    }

    /// The address arrives, and the link holds.
    // uses-cert: stamp GOLD 2239-C407-5DC0-3615
    void arriveAndSettle()
    {
        wifi_.api.state.faults.configure = boot_shell::kEspOk;
        wifi_.api.setAddress(boot_shell_test::kTestAddress);
        tickAt(Delay{2});
        const Delay next = Delay{2} + Delay{1};
        tickAt(next);
        dropAndReturn(next + Delay{1});
        tickAt(next + Delay{2} + boot_test::kExpectedSettle);
    }

    /// The driver leaves its link and makes a new one.
    // uses-cert: stamp GOLD 0B61-C28D-E54E-5E57
    void dropAndReturn(Delay start)
    {
        wifi_.api.clearAddress();
        tickAt(start);
        wifi_.api.setAddress(boot_shell_test::kTestAddress);
        tickAt(start + Delay{1});
    }

    /// The board is online on the safe network, which the job has looked at.
    // uses-cert: stamp GOLD 000C-5914-7181-8088
    void settleOnSafeNetwork()
    {
        ASSERT_TRUE(
            wifi_.station.connect(*stores_.safe.state.stored).has_value());
        wifi_.record.associate(boot_shell_test::kTestSsid);
        wifi_.api.setAddress(boot_shell_test::kTestAddress);
        tickAt(Delay{0});
        tickAt(boot_test::kExpectedSettle);
        ASSERT_EQ(cells_.status.get(), MirrorOutcome::SameAlready);
    }

    /// Asks for the other network while the driver keeps its address.
    // uses-cert: stamp GOLD E700-2FB2-13AD-EE79
    [[nodiscard]] bool joinNewer()
    {
        return wifi_.station
            .connect(network(boot_shell_test::kNewerTestSsid))
            .has_value();
    }

    /// Asks for the same network with another password while online.
    // uses-cert: stamp GOLD 97C7-1293-5D09-65B6
    [[nodiscard]] bool joinWithNewPassword()
    {
        return wifi_.station
            .connect(*boot::WifiCredentials::create(
                boot_shell_test::kTestSsid, kNewPassphrase))
            .has_value();
    }

    /// Two settle times pass, ticked at each end.
    // uses-cert: stamp GOLD 5A21-F20A-8834-6E4B
    void twoSettlesPass()
    {
        tickAt(boot_test::kExpectedSettle + Delay{1});
        tickAt(boot_test::kExpectedSettle * 2 + Delay{1});
        tickAt(boot_test::kExpectedSettle * 2 + boot_test::kExpectedSettle);
    }

    StationRig wifi_;
    Namespaces stores_;
    Cells cells_;
    boot::SavedCredentialsJoin rejoin_{cells_.revisions, stores_.prod,
                                       wifi_.station, cells_.presence};
    boot::SafeNetworkMirrorJob job_{{wifi_.station, wifi_.station.joined(),
                                     wifi_.linked, stores_.safe, stores_.safe,
                                     stores_.update, cells_.status}};
};

}  // namespace

// uses-cert: stamp GOLD 9FAE-A261-8692-4789
TEST_F(SafeCopyRaceTest, TheBoardOneStartEndsSameAlready)
{
    startAndSave(boot_shell_test::kTestSsid);

    EXPECT_EQ(cells_.status.get(), MirrorOutcome::SameAlready);
    EXPECT_EQ(stores_.safe.state.writes, 0);
}

// uses-cert: stamp GOLD 1692-BBD2-E10B-9C3D
TEST_F(SafeCopyRaceTest, TheBoardOneStartWithAnotherNetworkEndsCopied)
{
    startAndSave(boot_shell_test::kNewerTestSsid);

    EXPECT_EQ(cells_.status.get(), MirrorOutcome::Copied);
    ASSERT_TRUE(stores_.safe.state.stored.has_value());
    EXPECT_EQ(stores_.safe.state.stored->ssid(),
              boot_shell_test::kNewerTestSsid);
    EXPECT_EQ(wifi_.api.state.configuredSsid,
              boot_shell_test::kNewerTestSsid);
}

/// The driver takes and accepts the other network but stays on the first,
/// with its address: the record names a network that was never proven.
// uses-cert: stamp GOLD 4215-F0D4-3534-2B5D
TEST_F(SafeCopyRaceTest, AJoinOfBWhileOnAIsNeverCopiedBeforeBCarries)
{
    settleOnSafeNetwork();
    ASSERT_TRUE(joinNewer());

    twoSettlesPass();

    EXPECT_EQ(cells_.status.get(), MirrorOutcome::NotSettled);
    EXPECT_EQ(stores_.safe.state.writes, 0);

    const Delay moved = boot_test::kExpectedSettle * 2 * 2;
    wifi_.record.associate(boot_shell_test::kNewerTestSsid);
    dropAndReturn(moved);
    tickAt(moved + Delay{1} + boot_test::kExpectedSettle);

    EXPECT_EQ(cells_.status.get(), MirrorOutcome::Copied);
    ASSERT_TRUE(stores_.safe.state.stored.has_value());
    EXPECT_EQ(stores_.safe.state.stored->ssid(),
              boot_shell_test::kNewerTestSsid);
}

// The driver refuses the settings of the other network: nothing changes.
// uses-cert: stamp GOLD AC00-E59E-5D5F-6649
TEST_F(SafeCopyRaceTest, AJoinOfBWhileOnAIsNeverCopiedWhenSettingsAreRefused)
{
    settleOnSafeNetwork();
    wifi_.api.state.faults.configure = boot_shell_test::kEspErrWifiState;
    ASSERT_FALSE(joinNewer());

    twoSettlesPass();

    EXPECT_EQ(cells_.status.get(), MirrorOutcome::SameAlready);
    EXPECT_EQ(stores_.safe.state.writes, 0);
}

// The settings are taken and the join is refused: the record is emptied.
// uses-cert: stamp GOLD 8B87-7E18-962F-C677
TEST_F(SafeCopyRaceTest, AJoinOfBWhileOnAIsNeverCopiedWhenTheJoinIsRefused)
{
    settleOnSafeNetwork();
    wifi_.api.state.faults.join = boot_shell_test::kEspErrWifiState;
    ASSERT_FALSE(joinNewer());

    twoSettlesPass();

    EXPECT_EQ(cells_.status.get(), MirrorOutcome::NotSettled);
    EXPECT_EQ(stores_.safe.state.writes, 0);
}

/// The address the station holds was won with the old password.
// uses-cert: stamp GOLD 9297-CA7A-938C-FCE7
TEST_F(SafeCopyRaceTest, ANewPasswordOnTheSameNetworkWaitsForAFreshLink)
{
    settleOnSafeNetwork();
    ASSERT_TRUE(joinWithNewPassword());

    twoSettlesPass();

    EXPECT_EQ(cells_.status.get(), MirrorOutcome::NotSettled);
    EXPECT_EQ(stores_.safe.state.writes, 0);

    const Delay moved = boot_test::kExpectedSettle * 2 * 2;
    dropAndReturn(moved);
    tickAt(moved + Delay{1} + boot_test::kExpectedSettle);

    EXPECT_EQ(cells_.status.get(), MirrorOutcome::Copied);
    ASSERT_TRUE(stores_.safe.state.stored.has_value());
    EXPECT_EQ(stores_.safe.state.stored->password().reveal(),
              kNewPassphrase);
}

/// A driver that stays on the old association proves nothing, ever.
// uses-cert: stamp GOLD 3AF6-EB02-30BF-2953
TEST_F(SafeCopyRaceTest, ALinkThatIsNeverLeftNeverProvesTheNewPassword)
{
    settleOnSafeNetwork();
    ASSERT_TRUE(joinWithNewPassword());

    twoSettlesPass();
    tickAt(boot_test::kHoursOfUptime);

    EXPECT_EQ(cells_.status.get(), MirrorOutcome::NotSettled);
    EXPECT_EQ(stores_.safe.state.writes, 0);
}
