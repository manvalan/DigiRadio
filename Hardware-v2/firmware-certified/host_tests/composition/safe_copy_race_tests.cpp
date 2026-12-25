// uses-cert: stamp-file GOLD BF27-17E6-CC20-C437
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

/// The words the user saves for the network the board is on: a value that
/// reads as plain test data, so that no secret scanner takes it for a real one.
constexpr char kChangedNetworkWord[] = "changed-network-word";

/// A fake network with this name.
// uses-cert: stamp GOLD 9B78-ED87-D4F5-F39A
boot::WifiCredentials network(const char* ssid)
{
    return *boot::WifiCredentials::create(ssid,
                                          boot_shell_test::kTestPassphrase);
}

/// The station of the board over the fake driver.
// uses-cert: stamp GOLD B68E-0138-2530-D443
struct StationRig {
    boot_shell_test::FakeEspWifiApi api;
    boot_shell::ScanTurn turn;
    boot_shell::WifiStation station{api, turn};
    boot_shell_test::FakeEspApRecordApi record;
    boot_shell::IdfLinkedNetwork linked{record};
};

/// The two Wi-Fi namespaces and the update state.
// uses-cert: stamp GOLD F4D7-4B7E-2919-F6E7
struct Namespaces {
    boot_test::SafeFake prod;
    boot_test::SafeFake safe;
    boot_test::MarkFake newer;
    boot_test::UpdateFake update;
};

/// What the tasks publish to each other.
// uses-cert: stamp GOLD B79D-B01A-C1E0-28F7
struct Cells {
    boot::CredentialRevisionCell revisions;
    boot::CredentialPresenceCell presence;
    boot::MirrorStatusCell status;
};

/// The Wi-Fi task of the board, with the safe network already stored.
// uses-cert: stamp GOLD 1D3B-A9F8-6D23-61A3
class SafeCopyRaceTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 6305-100F-7E4D-3A7D
    SafeCopyRaceTest()
    {
        stores_.safe.state.stored = network(boot_shell_test::kTestSsid);
    }

    /// One round of the task, at this distance from the boot.
    // uses-cert: stamp GOLD BCE5-8691-04C7-D70B
    void tickAt(Delay sinceBoot)
    {
        wifi_.station.tick(at(sinceBoot));
        rejoin_.tick(at(sinceBoot));
        job_.tick(at(sinceBoot));
    }

    /// The boot joins the safe network; the production one is saved while
    /// that join is in flight, and the driver refuses new settings until the
    /// address arrives. Then the link holds for the settle time.
    // uses-cert: stamp GOLD 7A2B-F534-01CE-FAAF
    void startAndSave(const char* prodSsid)
    {
        stores_.prod.state.stored = network(prodSsid);
        stores_.newer.held = boot::ProductionNewer::Yes;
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
    // uses-cert: stamp GOLD 67AE-F476-BBFA-4380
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
    // uses-cert: stamp GOLD 3545-8FCA-DB22-6F34
    void dropAndReturn(Delay start)
    {
        wifi_.api.clearAddress();
        tickAt(start);
        wifi_.api.setAddress(boot_shell_test::kTestAddress);
        tickAt(start + Delay{1});
    }

    /// The board is online on the safe network, which the job has looked at.
    // uses-cert: stamp GOLD 5DC2-85A8-603E-EAA2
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
    // uses-cert: stamp GOLD 3CDB-EF8E-0E0D-654B
    [[nodiscard]] bool joinNewer()
    {
        stores_.newer.held = boot::ProductionNewer::Yes;
        return wifi_.station
            .connect(network(boot_shell_test::kNewerTestSsid))
            .has_value();
    }

    /// Asks for the same network with another password while online.
    // uses-cert: stamp GOLD 3B0F-2701-784A-49A6
    [[nodiscard]] bool joinWithNewPassword()
    {
        stores_.newer.held = boot::ProductionNewer::Yes;
        return wifi_.station
            .connect(*boot::WifiCredentials::create(
                boot_shell_test::kTestSsid, kChangedNetworkWord))
            .has_value();
    }

    /// Two settle times pass, ticked at each end.
    // uses-cert: stamp GOLD 121D-F056-FF10-8D3D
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
                                     wifi_.linked,
                                     {stores_.safe, stores_.safe,
                                      stores_.newer, stores_.prod},
                                     stores_.update, cells_.status}};
};

}  // namespace

// uses-cert: stamp GOLD 3ED5-2050-2536-098C
TEST_F(SafeCopyRaceTest, TheBoardOneStartEndsSameAlready)
{
    startAndSave(boot_shell_test::kTestSsid);

    EXPECT_EQ(cells_.status.get(), MirrorOutcome::SameAlready);
    EXPECT_EQ(stores_.safe.state.writes, 0);
}

// uses-cert: stamp GOLD C486-1B8D-D038-8D5B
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
// uses-cert: stamp GOLD 021A-7768-DBC9-C7C2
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
// uses-cert: stamp GOLD 6E32-DC32-B7D2-36DE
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
// uses-cert: stamp GOLD 4123-AAC3-AB16-9A93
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
// uses-cert: stamp GOLD 1645-6201-99C2-5577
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
              kChangedNetworkWord);
}

/// A driver that stays on the old association proves nothing, ever.
// uses-cert: stamp GOLD AFD5-63CE-CA5C-9E64
TEST_F(SafeCopyRaceTest, ALinkThatIsNeverLeftNeverProvesTheNewPassword)
{
    settleOnSafeNetwork();
    ASSERT_TRUE(joinWithNewPassword());

    twoSettlesPass();
    tickAt(boot_test::kHoursOfUptime);

    EXPECT_EQ(cells_.status.get(), MirrorOutcome::NotSettled);
    EXPECT_EQ(stores_.safe.state.writes, 0);
}
