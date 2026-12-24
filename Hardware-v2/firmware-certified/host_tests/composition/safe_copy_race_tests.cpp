// uses-cert: stamp-file GOLD 84FF-C429-FC2F-CE4E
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
// uses-cert: stamp GOLD 54CE-BE9C-3BFC-A233
struct Namespaces {
    boot_test::SafeFake prod;
    boot_test::SafeFake safe;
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
// uses-cert: stamp GOLD D74A-AEC5-827D-F46A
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
    // uses-cert: stamp GOLD CAB9-6FC8-07D9-E534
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
    // uses-cert: stamp GOLD 7D1F-A6A6-3F0C-3627
    void arriveAndSettle()
    {
        wifi_.api.state.faults.configure = boot_shell::kEspOk;
        wifi_.api.setAddress(boot_shell_test::kTestAddress);
        tickAt(Delay{2});
        const Delay next = Delay{2} + Delay{1};
        tickAt(next);
        tickAt(next + boot_test::kExpectedSettle);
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
    // uses-cert: stamp GOLD 769F-E10C-A601-B61E
    [[nodiscard]] bool joinNewer()
    {
        return wifi_.station
            .connect(network(boot_shell_test::kNewerTestSsid))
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
                                     wifi_.linked, stores_.safe, stores_.safe,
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
// uses-cert: stamp GOLD C727-531F-8202-F866
TEST_F(SafeCopyRaceTest, AJoinOfBWhileOnAIsNeverCopiedBeforeBCarries)
{
    settleOnSafeNetwork();
    ASSERT_TRUE(joinNewer());

    twoSettlesPass();

    EXPECT_EQ(cells_.status.get(), MirrorOutcome::NotSettled);
    EXPECT_EQ(stores_.safe.state.writes, 0);

    const Delay moved = boot_test::kExpectedSettle * 2 * 2;
    wifi_.record.associate(boot_shell_test::kNewerTestSsid);
    tickAt(moved);
    tickAt(moved + boot_test::kExpectedSettle);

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
