// uses-cert: stamp-file GOLD 1993-6BC5-94AB-7B4B
/// @file
/// Password record in NVS.

#include "ble_shell/nvs_password_store.hpp"

#include <array>
#include <cstdint>
#include <span>
#include <utility>

#include "ble_maint/ble_constants.hpp"

namespace ble_shell {

namespace {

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

// uses-cert: stamp GOLD 0F6D-4F80-62D7-C725
NvsPasswordStore::NvsPasswordStore(boot_shell::NvsBlobStore& blobs) noexcept
    : blobs_(blobs)
{
}

std::expected<std::optional<ble_maint::PasswordRecord>, ble_maint::StoreError>
// uses-cert: stamp GOLD BC7D-C739-7DCD-E201
NvsPasswordStore::load() const
{
    std::array<std::uint8_t, ble_maint::kRecordMaxBytes> buffer{};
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
        return std::unexpected(ble_maint::StoreError::Corrupt);
    }
    return std::optional<ble_maint::PasswordRecord>{std::move(*record)};
}

// uses-cert: stamp GOLD 04F8-02AF-A15A-C88C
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
