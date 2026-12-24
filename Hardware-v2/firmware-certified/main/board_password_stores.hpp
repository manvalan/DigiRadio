// uses-cert: stamp-file GOLD 6DCA-7884-7B68-2E14
/// @file
/// The stores of the password of the board, built in their order.
#pragma once

#include "ble_maint/board_password_writer.hpp"
#include "ble_maint/stored_ways_in.hpp"
#include "ble_shell/nvs_password_store.hpp"
#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/nvs_blob_store.hpp"
#include "boot_shell/nvs_board_ap_secret.hpp"

namespace firmware {

/// The password of the board: the record of the maintenance link, the access
/// point secret, the writer of both and what they give as ways in.
// uses-cert: stamp GOLD 9B1F-01A8-96D4-EBB6
struct BoardPasswordStores {
    /// Builds the stores over the NVS seam, which must outlive them.
    explicit BoardPasswordStores(boot_shell::IEspNvsApi& nvs);

    /// Blobs of the BLE namespace, where the password record is kept.
    boot_shell::NvsBlobStore recordBlobs;
    /// Password record of the BLE maintenance.
    ble_shell::NvsPasswordStore records;
    /// Blobs of the namespace of the access point secret.
    boot_shell::NvsBlobStore apBlobs;
    /// Access point secret of the board.
    boot_shell::NvsBoardApSecret apSecret;
    /// Writes the record and the secret, both or neither.
    ble_maint::BoardPasswordWriter writer;
    /// Whether the two records give any way into the board.
    ble_maint::StoredWaysIn waysIn{records, apSecret};
};

}  // namespace firmware
