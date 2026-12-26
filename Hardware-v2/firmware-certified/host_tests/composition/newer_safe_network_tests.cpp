// uses-cert: stamp-file GOLD 7D54-C901-4918-2296
/// @file
/// Board three: the recovery gave the safe namespace a newer network, and
/// the board joins the old production one. The stores, the writers, the
/// mark, the station, the rejoin and the job are the real ones, over a fake
/// driver and a fake NVS.
#include <gtest/gtest.h>

#include <string>

#include "../boot_core/mirror_fakes.hpp"
#include "../boot_core/test_constants.hpp"
#include "../instant_at.hpp"
#include "boot/announcing_credential_sink.hpp"
#include "boot/marking_credential_sink.hpp"
#include "boot/safe_network_mirror_job.hpp"
#include "boot/saved_credentials_join.hpp"
#include "boot_shell/nvs_namespaces.hpp"
#include "boot_shell/nvs_production_newer_mark.hpp"
#include "boot_shell/nvs_safe_network_mirror.hpp"
#include "boot_shell/nvs_wifi_prod_store.hpp"
#include "boot_shell/safe_wifi_credentials.hpp"
#include "boot_shell/scan_turn.hpp"
#include "boot_shell/wifi_station.hpp"
#include "fake_esp_nvs_api.hpp"
#include "fake_esp_nvs_text_writer.hpp"
#include "fake_esp_wifi_api.hpp"
#include "shell_test_constants.hpp"

namespace {

using test_time::at;
using Delay = core::Delay<core::ms>;

constexpr char kOld[] = "home-old-net";
constexpr char kRecovery[] = "home-recovery-net";
constexpr char kSaved[] = "home-saved-net";
constexpr char kLater[] = "home-later-net";

// uses-cert: stamp GOLD 8733-2F5C-7EED-4080
boot::WifiCredentials network(const char* ssid)
{
    return *boot::WifiCredentials::create(ssid,
                                          boot_shell_test::kTestPassphrase);
}

/// The two namespaces over one fake NVS, and their real writers.
// uses-cert: stamp GOLD 522A-4A8B-E983-60A0
struct Stores {
    boot_shell_test::FakeEspNvsApi nvs;
    boot_shell_test::FakeEspNvsTextWriter text{nvs};
    boot_shell::NvsBlobStore blobs{nvs, boot_shell::kWifiProdNamespace};
    boot_shell::NvsWifiProdStore prod{blobs};
    boot_shell::NvsProductionNewerMark newer{blobs};
    boot_shell::SafeWifiCredentials safe{nvs};
    boot_shell::NvsSafeNetworkMirror mirror{nvs, text};
};

/// The user's save, as the routes make it.
// uses-cert: stamp GOLD 3E7A-68F6-82F7-7D90
struct Saving {
    // uses-cert: stamp GOLD 8242-BA47-E570-7132
    explicit Saving(Stores& stores) : marking(stores.prod, stores.newer) {}

    boot::MarkingCredentialSink marking;
    boot::CredentialRevisionCell revisions;
    boot::AnnouncingCredentialSink sink{marking, revisions};
};

// uses-cert: stamp GOLD E068-3CE4-807F-F06E
struct Radio {
    boot_shell_test::FakeEspWifiApi api;
    boot_shell::ScanTurn turn;
    boot_shell::WifiStation station{api, turn};
    boot_test::LinkedFake link;
};

// uses-cert: stamp GOLD F182-DD59-D8C7-ED5B
struct Cells {
    boot::CredentialPresenceCell presence;
    boot::MirrorStatusCell status;
    boot_test::UpdateFake update;
};

// uses-cert: stamp GOLD E605-07E6-F00E-7316
class BoardThreeTest : public ::testing::Test {
protected:
    /// The production namespace holds the old network, the safe one the
    /// network the recovery was given later.
    // uses-cert: stamp GOLD C9E4-6F36-3076-78F8
    BoardThreeTest()
    {
        EXPECT_TRUE(stores_.prod.save(network(kOld)));
        EXPECT_TRUE(stores_.mirror.store(*boot::SafeCopyCredentials::make(
            kRecovery, boot_shell_test::kTestPassphrase)));
    }

    // uses-cert: stamp GOLD 7605-CBEE-E1E4-C1EB
    void tick()
    {
        now_ = now_ + Delay{1};
        radio_.station.tick(at(now_));
        rejoin_.tick(at(now_));
        job_.tick(at(now_));
    }

    /// The joined network gives an address and holds it.
    // uses-cert: stamp GOLD F388-F624-D11F-E05B
    void settle()
    {
        radio_.link.ssid = radio_.api.state.configuredSsid;
        radio_.api.setAddress(boot_shell_test::kTestAddress);
        tick();
        now_ = now_ + boot_test::kExpectedSettle;
        tick();
    }

    // uses-cert: stamp GOLD 0737-F4A2-AF02-86C8
    [[nodiscard]] std::string safeName() const
    {
        return std::string(stores_.safe.read()->ssid());
    }

    // uses-cert: stamp GOLD 31D6-55CB-1664-14E4
    void joinOld()
    {
        ASSERT_TRUE(radio_.station.connect(*stores_.prod.read()));
        settle();
    }

    Stores stores_;
    Saving saving_{stores_};
    Radio radio_;
    Cells cells_;
    boot::SavedCredentialsJoin rejoin_{saving_.revisions, stores_.prod,
                                       radio_.station, cells_.presence};
    boot::SafeNetworkMirrorJob job_{
        {radio_.station, radio_.station.joined(), radio_.link,
         {stores_.safe, stores_.mirror, stores_.newer, stores_.prod},
         cells_.update,
         cells_.status}};
    Delay now_{0};
};

}  // namespace

// uses-cert: stamp GOLD 2129-6BAC-0EF8-B7BA
TEST_F(BoardThreeTest, TheOldProductionNetworkLeavesTheNewerSafeOne)
{
    joinOld();

    EXPECT_EQ(safeName(), kRecovery);
    EXPECT_EQ(cells_.status.get(), boot::MirrorOutcome::SafeKept);
}

// uses-cert: stamp GOLD 4C08-8978-0FAE-B065
TEST_F(BoardThreeTest, ANetworkTheUserSavesAfterwardsIsCopied)
{
    joinOld();

    ASSERT_TRUE(saving_.sink.save(network(kSaved)).has_value());
    ASSERT_EQ(stores_.newer.read(), boot::ProductionNewer::Yes);
    radio_.api.clearAddress();
    tick();
    settle();

    EXPECT_EQ(safeName(), kSaved);
    EXPECT_EQ(stores_.newer.read(), boot::ProductionNewer::No);
}

/// The user saves what the safe namespace holds, so nothing is copied; then
/// the recovery gives a newer network, and the board joins the saved one.
// uses-cert: stamp GOLD 953A-4F28-CB32-3C32
TEST_F(BoardThreeTest, ASaveOfTheHeldNetworkDoesNotReplaceALaterRecovery)
{
    ASSERT_TRUE(saving_.sink.save(network(kRecovery)).has_value());
    tick();
    settle();
    EXPECT_EQ(stores_.newer.read(), boot::ProductionNewer::No);

    ASSERT_TRUE(stores_.mirror.store(*boot::SafeCopyCredentials::make(
        kLater, boot_shell_test::kTestPassphrase)));
    radio_.api.clearAddress();
    tick();
    settle();

    EXPECT_EQ(safeName(), kLater);
    EXPECT_EQ(cells_.status.get(), boot::MirrorOutcome::SafeKept);
}
