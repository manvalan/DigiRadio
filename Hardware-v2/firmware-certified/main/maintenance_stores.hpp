// uses-cert: stamp-file GOLD 5246-078E-AC49-75D8
/// @file
/// The NVS stores of the maintenance: board password and Wi-Fi credentials.
#pragma once

#include "ble_maint/access_health_section.hpp"
#include "board_password_stores.hpp"
#include "boot/announcing_credential_sink.hpp"
#include "boot/credential_revision_cell.hpp"
#include "boot/saved_networks.hpp"
#include "boot/wifi_credential_source.hpp"
#include "boot_shell/nvs_blob_store.hpp"
#include "boot_shell/nvs_wifi_prod_store.hpp"

namespace firmware {

struct StorageSeams;

/// The password of the board and the Wi-Fi credentials, kept in NVS.
// uses-cert: stamp GOLD 8D9C-991C-FD62-9673
struct MaintenanceStores {
    /// Builds the stores over the NVS seam; the safe credentials are the
    /// fallback of the production ones.
    MaintenanceStores(StorageSeams& storage,
                      const boot::IWifiCredentialSource& safe);

    /// Record and access point secret of the password of the board.
    BoardPasswordStores password;
    /// Blobs of the production Wi-Fi namespace.
    boot_shell::NvsBlobStore wifiBlobs;
    /// Production Wi-Fi credentials; the safe namespace is never written.
    boot_shell::NvsWifiProdStore wifi;
    /// Number of the last save, from the BLE task to the Wi-Fi task.
    boot::CredentialRevisionCell revisions;
    /// What wifi-set writes through: saves, then announces.
    boot::AnnouncingCredentialSink sink{wifi, revisions};
    /// The saved networks; the boot joins the production one, else the
    /// safe one.
    boot::SavedNetworks credentials;
    /// The "access" health member: which records the board holds.
    ble_maint::AccessHealthSection access;
};

}  // namespace firmware
