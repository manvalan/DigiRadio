// uses-cert: stamp-file GOLD A845-9964-7A3F-A7DD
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
// uses-cert: stamp GOLD 4602-28B8-10FF-2224
class RecordBuffer {
public:
    /// Erases the bytes.
    // uses-cert: stamp GOLD 4F20-FB4E-4654-9A44
    ~RecordBuffer() { bytes.fill(0); }

    /// Bytes of the longest record.
    std::array<std::uint8_t, boot::kWifiRecordMaxBytes> bytes{};
};

}  // namespace

// uses-cert: stamp GOLD 81ED-63C7-CD36-D5CD
NvsWifiProdStore::NvsWifiProdStore(NvsBlobStore& blobs) noexcept
    : blobs_(blobs)
{
}

std::expected<boot::WifiCredentials, boot::CredError>
// uses-cert: stamp GOLD E655-CECE-B963-64AD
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

// uses-cert: stamp GOLD 947F-EE58-5FC7-DAC0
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
