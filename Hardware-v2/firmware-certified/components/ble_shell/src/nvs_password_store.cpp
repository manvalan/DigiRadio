// uses-cert: stamp-file GOLD 1940-35EA-47E0-89E6
/// @file
/// Password record in NVS.

#include "ble_shell/nvs_password_store.hpp"

#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include "ble_maint/ble_constants.hpp"

namespace ble_shell {

namespace {

/// What the record store reports for bytes it cannot read as a record.
// uses-cert: stamp GOLD 0F70-F5B1-7805-63DF
ble_maint::StoreError refusedRecordOf(ble_maint::RecordError error)
{
    return error == ble_maint::RecordError::NewerVersion
               ? ble_maint::StoreError::NewerVersion
               : ble_maint::StoreError::Corrupt;
}

/// Maps a failure of the blob store to what the record store reports.
// uses-cert: stamp GOLD AB9D-7CEE-E842-4AD1
ble_maint::StoreError storeErrorOf(boot_shell::BlobError error)
{
    if (error == boot_shell::BlobError::TooLarge) {
        return ble_maint::StoreError::Corrupt;
    }
    const bool reading = error == boot_shell::BlobError::ReadFailed ||
                         error == boot_shell::BlobError::OpenFailed;
    return reading ? ble_maint::StoreError::ReadFailed
                   : ble_maint::StoreError::WriteFailed;
}

}  // namespace

// uses-cert: stamp GOLD F106-130B-2DB9-10E5
NvsPasswordStore::NvsPasswordStore(boot_shell::NvsBlobStore& blobs) noexcept
    : blobs_(blobs)
{
}

std::expected<std::optional<ble_maint::PasswordRecord>, ble_maint::StoreError>
// uses-cert: stamp GOLD 1B97-4D1C-0891-7DE3
NvsPasswordStore::load() const
{
    std::vector<std::uint8_t> buffer(ble_maint::kRecordReadBytes);
    const auto size = blobs_.read(kPasswordRecordKey, buffer);
    if (!size) {
        return std::unexpected(storeErrorOf(size.error()));
    }
    if (!size->has_value()) {
        return std::optional<ble_maint::PasswordRecord>{};
    }
    auto record = ble_maint::PasswordRecord::parse(
        std::span<const std::uint8_t>(buffer).first(**size));
    if (!record) {
        return std::unexpected(refusedRecordOf(record.error()));
    }
    return std::optional<ble_maint::PasswordRecord>{std::move(*record)};
}

// uses-cert: stamp GOLD 29BA-ED76-5E5A-0808
std::expected<void, ble_maint::StoreError> NvsPasswordStore::save(
    const ble_maint::PasswordRecord& record)
{
    const auto written = blobs_.write(kPasswordRecordKey, record.serialize());
    if (!written) {
        return std::unexpected(storeErrorOf(written.error()));
    }
    return {};
}

}  // namespace ble_shell
