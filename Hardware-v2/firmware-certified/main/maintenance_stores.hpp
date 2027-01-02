// uses-cert: stamp-file GOLD 0F20-D468-DE27-9FF1
/// @file
/// The NVS stores of the maintenance: board password and Wi-Fi credentials.
#pragma once

#include "ble_maint/access_health_section.hpp"
#include "ble_maint/ble_window_cell.hpp"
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
// uses-cert: stamp GOLD 88D9-F003-D270-52E6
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
    /// The window of the BLE: written by its task, read by the health card.
    ble_maint::BleWindowCell bleWindow;
    /// The "access" health member: which records the board holds, and the
    /// window of the BLE.
    ble_maint::AccessHealthSection access;
};

}  // namespace firmware
