// uses-cert: stamp-file GOLD 7E7F-88BC-0888-C031
/// @file
/// The password record kept in the NVS namespace of the maintenance link.
#pragma once

#include "ble_maint/password_store.hpp"
#include "boot_shell/nvs_blob_store.hpp"

namespace ble_shell {

/// NVS key of the password record.
constexpr char kPasswordRecordKey[] = "pw_rec";

/// Loads and saves the record as one blob. A corrupt record is reported and
/// never erased or rewritten here: the board goes on with the link off.
// uses-cert: stamp GOLD 7459-0A5D-5B12-E8FE
class NvsPasswordStore final : public ble_maint::IPasswordStore {
public:
    /// Works through the blob store, which must outlive this store.
    explicit NvsPasswordStore(boot_shell::NvsBlobStore& blobs) noexcept;

    /// The record, nothing when there is none, an error when it is corrupt.
    [[nodiscard]] std::expected<std::optional<ble_maint::PasswordRecord>,
                                ble_maint::StoreError>
    load() const override;

    /// Replaces the record; the old one stays when the write fails.
    [[nodiscard]] std::expected<void, ble_maint::StoreError> save(
        const ble_maint::PasswordRecord& record) override;

private:
    boot_shell::NvsBlobStore& blobs_;
};

}  // namespace ble_shell
