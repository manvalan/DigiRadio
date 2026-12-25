// uses-cert: stamp-file GOLD BF22-125D-DB98-564F
/// @file
/// The radio moved to a new house: the production network is gone, the safe
/// copy holds the new one. The stores, the station, the scan and the
/// adoption are the real ones, over a fake driver and a fake NVS.

#include <string>

#include <gtest/gtest.h>

#include "../boot_core/mirror_fakes.hpp"
#include "../boot_core/test_constants.hpp"
#include "../instant_at.hpp"
#include "boot/partition_constants.hpp"
#include "boot/safe_copy_adoption.hpp"
#include "boot/saved_networks.hpp"
#include "boot_shell/nvs_blob_store.hpp"
#include "boot_shell/nvs_namespaces.hpp"
#include "boot_shell/nvs_wifi_prod_store.hpp"
#include "boot_shell/safe_wifi_credentials.hpp"
#include "boot_shell/saved_network_scan.hpp"
#include "boot_shell/wifi_station.hpp"
#include "fake_esp_nvs_api.hpp"
#include "fake_esp_wifi_api.hpp"
#include "fake_roam_scan_api.hpp"
#include "fake_scan_permit.hpp"
#include "shell_test_constants.hpp"

namespace {

using Delay = core::Delay<core::ms>;
constexpr char kOld[] = "home-old-net";
constexpr char kNew[] = "home-new-net";

/// The key of a safe value in the fake.
// uses-cert: stamp GOLD 7604-90E1-6B57-A6F3
std::string safeKey(const char* key)
{
    return std::string(boot::kSafeWifiNamespace) + "/" + key;
}

/// The real stores over one fake NVS.
// uses-cert: stamp GOLD DF43-BE0A-AA75-25CB
struct Stores {
    boot_shell_test::FakeEspNvsApi nvs;
    boot_shell::NvsBlobStore blobs{nvs, boot_shell::kWifiProdNamespace};
    boot_shell::NvsWifiProdStore prod{blobs};
    boot_shell::SafeWifiCredentials safe{nvs};
    boot::SavedNetworks saved{prod, safe};
};

/// The station and the radio that scans, with the new network on the air.
// uses-cert: stamp GOLD 02C6-5001-E6FF-3046
struct Radio {
    boot_shell_test::FakeEspWifiApi api;
    boot_shell::ScanTurn turn;
    boot_shell::WifiStation station{api, turn};
    boot_shell_test::FakeRoamScanApi scans{turn};
    boot_shell::RoamScanner scanner{scans, turn};
    boot_shell_test::FakeScanPermit permit;
};

/// What the tasks publish, and the association of the station.
// uses-cert: stamp GOLD DF81-4971-B997-5C65
struct Cells {
    boot::CredentialRevisionCell revisions;
    boot::WifiStatusCell status;
    boot_test::LinkedFake link;
};

/// The Wi-Fi task of a board that was moved.
// uses-cert: stamp GOLD A1EF-AA0B-6FDC-2069
class MovedRadioTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 70F6-ACDA-D187-F978
    MovedRadioTest()
    {
        auto& nvs = stores_.nvs.state;
        nvs.texts[safeKey(boot::kSafeWifiSsidKey)] = kNew;
        nvs.texts[safeKey(boot::kSafeWifiPassKey)] =
            boot_shell_test::kTestPassphrase;
        EXPECT_TRUE(stores_.prod.save(*boot::WifiCredentials::create(
            kOld, boot_shell_test::kTestPassphrase)));
        radio_.scans.air.onAir = {{kNew, boot_test::kHeardStrong}};
        radio_.station.follow(scan_);
        EXPECT_TRUE(radio_.station.connect(*stores_.saved.read()));
    }

    /// Ticks the task once a second, as far as the given instant.
    // uses-cert: stamp GOLD 3B6C-27AF-D367-4AD1
    void runTo(std::uint32_t lastMs)
    {
        for (; nowMs_ <= lastMs; nowMs_ += boot_shell_test::kPlanStepMs) {
            radio_.station.tick(test_time::at(Delay{nowMs_}));
            adoption_.tick(test_time::at(Delay{nowMs_}));
        }
    }

    /// The router of the joined network gives the station an address.
    // uses-cert: stamp GOLD 55D8-6DA6-8360-86B6
    void giveAddress()
    {
        cells_.link.ssid = radio_.api.state.configuredSsid;
        radio_.api.setAddress(boot_shell_test::kPlanAddress);
        runTo(nowMs_ + boot_shell_test::kPlanStepMs);
    }

    Stores stores_;
    Radio radio_;
    Cells cells_;
    boot_shell::SavedNetworkScan scan_{
        {stores_.saved, radio_.scanner, radio_.permit}};
    boot::SafeCopyAdoption adoption_{{radio_.station,
                                      radio_.station.joined(),
                                      cells_.link,
                                      {stores_.prod, stores_.prod},
                                      stores_.safe,
                                      cells_.revisions,
                                      cells_.status}};
    std::uint32_t nowMs_ = 0;
};

}  // namespace

/// The new network is joined, then written over the old production one; the
/// safe namespace is left exactly as it was and nothing is erased.
// uses-cert: stamp GOLD CD80-341C-3C2B-C890
TEST_F(MovedRadioTest, JoinsTheNewNetworkAndAdoptsIt)
{
    const auto safeBefore = stores_.nvs.state.texts;
    runTo(boot_shell_test::kPlanFirstRetryMs);
    EXPECT_EQ(radio_.api.state.configuredSsid, kNew);
    EXPECT_EQ(stores_.prod.read()->ssid(), kOld);
    giveAddress();
    EXPECT_EQ(stores_.prod.read()->ssid(), kNew);
    EXPECT_EQ(stores_.nvs.state.texts, safeBefore);
    EXPECT_EQ(cells_.status.read().origin, boot::CredentialOrigin::SafeCopy);
}

/// Without an address the old production network stays.
// uses-cert: stamp GOLD 9DD8-C35A-F6C0-11A9
TEST_F(MovedRadioTest, WithoutAnAddressNothingIsWritten)
{
    const int writes = stores_.nvs.state.counts.writes;
    runTo(boot_shell_test::kPlanLongMs);
    EXPECT_EQ(stores_.nvs.state.counts.writes, writes);
    EXPECT_EQ(stores_.prod.read()->ssid(), kOld);
}
