// uses-cert: stamp-file GOLD E9A0-2950-4551-6EAD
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
#include "boot_shell/scan_turn.hpp"
#include "boot_shell/wifi_station.hpp"
#include "fake_esp_wifi_api.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::MirrorOutcome;
using test_time::at;
using Delay = core::Delay<core::ms>;

/// A fake network with this name.
// uses-cert: stamp GOLD 6CA4-E5BC-B0E7-7890
boot::WifiCredentials network(const char* ssid)
{
    return *boot::WifiCredentials::create(ssid,
                                          boot_shell_test::kTestPassphrase);
}

/// The station of the board over the fake driver.
// uses-cert: stamp GOLD 390A-B9B0-0A1B-CF48
struct StationRig {
    boot_shell_test::FakeEspWifiApi api;
    boot_shell::ScanTurn turn;
    boot_shell::WifiStation station{api, turn};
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
// uses-cert: stamp GOLD 057D-09E3-92C3-B7BE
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
    // uses-cert: stamp GOLD ADB0-1C37-A535-F46A
    void startAndSave(const char* prodSsid)
    {
        stores_.prod.state.stored = network(prodSsid);
        ASSERT_TRUE(
            wifi_.station.connect(*stores_.safe.state.stored).has_value());
        tickAt(Delay{0});
        wifi_.api.state.faults.configure = boot_shell_test::kEspErrWifiState;
        cells_.revisions.advance();
        tickAt(Delay{1});
        arriveAndSettle();
    }

    /// The address arrives, and the link holds.
    // uses-cert: stamp GOLD 680D-EC0E-5001-5D41
    void arriveAndSettle()
    {
        wifi_.api.state.faults.configure = boot_shell::kEspOk;
        wifi_.api.setAddress(boot_shell_test::kTestAddress);
        tickAt(Delay{2});
        const Delay next = Delay{2} + Delay{1};
        tickAt(next);
        tickAt(next + boot_test::kExpectedSettle);
    }

    StationRig wifi_;
    Namespaces stores_;
    Cells cells_;
    boot::SavedCredentialsJoin rejoin_{cells_.revisions, stores_.prod,
                                       wifi_.station, cells_.presence};
    boot::SafeNetworkMirrorJob job_{{wifi_.station, wifi_.station.joined(),
                                     stores_.safe, stores_.safe,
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
