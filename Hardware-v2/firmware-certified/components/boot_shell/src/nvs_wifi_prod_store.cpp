// uses-cert: stamp-file GOLD 2C72-4F34-E712-4E3F
/// @file
/// Production Wi-Fi credentials in NVS: one record, wiped after use.

#include "boot_shell/nvs_wifi_prod_store.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>

#include "boot/wifi_credential_record.hpp"
#include "boot/wifi_record_constants.hpp"

namespace boot_shell {

namespace {

/// Buffer of the record that erases itself, so no copy of the passphrase
/// stays on the stack of the task.
// uses-cert: stamp GOLD 9320-A329-22F8-686C
class RecordBuffer {
public:
    /// Erases the bytes.
    // uses-cert: stamp GOLD FC91-0B89-19FA-248F
    ~RecordBuffer() { bytes.fill(0); }

    /// Bytes of the longest record.
    std::array<std::uint8_t, boot::kWifiRecordMaxBytes> bytes{};
};

}  // namespace

// uses-cert: stamp GOLD C49E-DF72-DF9A-9887
NvsWifiProdStore::NvsWifiProdStore(NvsBlobStore& blobs) noexcept
    : blobs_(blobs)
{
}

std::expected<boot::WifiCredentials, boot::CredError>
// uses-cert: stamp GOLD 9FD5-7208-F483-9802
NvsWifiProdStore::read() const
{
    RecordBuffer buffer;
    const auto size = blobs_.read(kWifiProdRecordKey, buffer.bytes);
    if (!size) {
        return std::unexpected(boot::CredError::StoreUnavailable);
    }
    if (!size->has_value()) {
        return std::unexpected(boot::CredError::SsidMissing);
    }
    return boot::decodeWifiCredentials(
        std::span<const std::uint8_t>(buffer.bytes).first(**size));
}

// uses-cert: stamp GOLD C773-15F1-4513-9415
std::expected<void, boot::CredError> NvsWifiProdStore::save(
    const boot::WifiCredentials& credentials)
{
    auto record = boot::encodeWifiCredentials(credentials);
    const auto written = blobs_.write(kWifiProdRecordKey, record);
    std::fill(record.begin(), record.end(), 0);
    if (!written) {
        return std::unexpected(boot::CredError::StoreUnavailable);
    }
    return {};
}

}  // namespace boot_shell
