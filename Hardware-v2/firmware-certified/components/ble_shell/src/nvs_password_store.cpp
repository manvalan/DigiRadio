// uses-cert: stamp-file GOLD 77E2-D3C3-00DB-3638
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
// uses-cert: stamp GOLD A2E7-2C88-B044-21B7
ble_maint::StoreError refusedRecordOf(ble_maint::RecordError error)
{
    return error == ble_maint::RecordError::NewerVersion
               ? ble_maint::StoreError::NewerVersion
               : ble_maint::StoreError::Corrupt;
}

/// Maps a failure of the blob store to what the record store reports.
// uses-cert: stamp GOLD 9153-4F14-2F64-60AB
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

// uses-cert: stamp GOLD 657C-E5C8-5E3F-232B
NvsPasswordStore::NvsPasswordStore(boot_shell::NvsBlobStore& blobs) noexcept
    : blobs_(blobs)
{
}

std::expected<std::optional<ble_maint::PasswordRecord>, ble_maint::StoreError>
// uses-cert: stamp GOLD B010-BF62-999F-F0E1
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

// uses-cert: stamp GOLD 6192-94E2-73A5-AF5F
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
