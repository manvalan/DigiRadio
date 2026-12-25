// uses-cert: stamp-file GOLD E0A9-56FF-FF5D-68A8
/// @file
/// The NVS stores of the maintenance: board password and Wi-Fi credentials.
#pragma once

#include "ble_maint/access_health_section.hpp"
#include "board_password_stores.hpp"
#include "boot/announcing_credential_sink.hpp"
#include "boot/credential_revision_cell.hpp"
#include "boot/marking_credential_sink.hpp"
#include "boot/saved_networks.hpp"
#include "boot/wifi_credential_source.hpp"
#include "boot_shell/nvs_blob_store.hpp"
#include "boot_shell/nvs_production_newer_mark.hpp"
#include "boot_shell/nvs_wifi_prod_store.hpp"

namespace firmware {

struct StorageSeams;

/// The production Wi-Fi namespace: its record, the mark of a user save and
/// the writer the user's saves go through.
// uses-cert: stamp GOLD DF85-6792-425B-F2F5
struct ProductionWifi {
    /// Blobs of the namespace.
    boot_shell::NvsBlobStore blobs;
    /// Production Wi-Fi credentials; the safe namespace is never written.
    boot_shell::NvsWifiProdStore store{blobs};
    /// Whether a save is newer than the last copy into the safe namespace.
    boot_shell::NvsProductionNewerMark newer{blobs};
    /// Saves the network and marks it newer.
    boot::MarkingCredentialSink marking{store, newer};
};

/// The password of the board and the Wi-Fi credentials, kept in NVS.
// uses-cert: stamp GOLD CECF-00B2-031A-91E7
struct MaintenanceStores {
    /// Builds the stores over the NVS seam; the safe credentials are the
    /// fallback of the production ones.
    MaintenanceStores(StorageSeams& storage,
                      const boot::IWifiCredentialSource& safe);

    /// Record and access point secret of the password of the board.
    BoardPasswordStores password;
    /// The production Wi-Fi namespace.
    ProductionWifi production;
    /// Number of the last save, from the BLE task to the Wi-Fi task.
    boot::CredentialRevisionCell revisions;
    /// What the user saves through: saves, marks, then announces.
    boot::AnnouncingCredentialSink sink{production.marking, revisions};
    /// The saved networks; the boot joins the production one, else the
    /// safe one.
    boot::SavedNetworks credentials;
    /// The "access" health member: which records the board holds.
    ble_maint::AccessHealthSection access;
};

}  // namespace firmware
