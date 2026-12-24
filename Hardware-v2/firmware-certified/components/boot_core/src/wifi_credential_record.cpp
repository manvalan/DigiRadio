// uses-cert: stamp-file GOLD 7B82-C2CD-19EE-3989
/// @file
/// Wi-Fi credentials record: encode whole, decode checked.

#include "boot/wifi_credential_record.hpp"

#include <string_view>

#include "boot/wifi_record_constants.hpp"

namespace boot {

namespace {

/// Appends the bytes of the text.
// uses-cert: stamp GOLD E36E-A2BE-CAE9-C1A5
void append(std::vector<std::uint8_t>& record, std::string_view text)
{
    record.insert(record.end(), text.begin(), text.end());
}

/// Text of the given length at the offset of the record.
// uses-cert: stamp GOLD DD6A-B94F-D31E-D14F
std::string_view textAt(std::span<const std::uint8_t> record,
                        std::size_t offset, std::size_t length)
{
    return std::string_view(
        reinterpret_cast<const char*>(record.data()) + offset, length);
}

/// True when the record has the header, the version of this firmware, and
/// exactly the bytes the two lengths announce.
// uses-cert: stamp GOLD 8E27-7B61-17E1-6678
bool isWellFormed(std::span<const std::uint8_t> record)
{
    if (record.size() < kWifiRecordHeaderBytes ||
        record[0] != kWifiRecordVersion) {
        return false;
    }
    const std::size_t announced = kWifiRecordHeaderBytes +
                                  record[kWifiRecordSsidLengthAt] +
                                  record[kWifiRecordPassLengthAt];
    return record.size() == announced;
}

}  // namespace

// uses-cert: stamp GOLD 5764-485A-1D4C-3120
std::vector<std::uint8_t> encodeWifiCredentials(
    const WifiCredentials& credentials)
{
    const std::string_view ssid = credentials.ssid();
    const std::string_view pass = credentials.password().reveal();
    std::vector<std::uint8_t> record;
    record.reserve(kWifiRecordHeaderBytes + ssid.size() + pass.size());
    record.push_back(kWifiRecordVersion);
    record.push_back(static_cast<std::uint8_t>(ssid.size()));
    record.push_back(static_cast<std::uint8_t>(pass.size()));
    append(record, ssid);
    append(record, pass);
    return record;
}

// uses-cert: stamp GOLD 6E19-93D8-8E2D-4491
std::expected<WifiCredentials, CredError> decodeWifiCredentials(
    std::span<const std::uint8_t> record)
{
    if (!isWellFormed(record)) {
        return std::unexpected(CredError::StoreUnavailable);
    }
    const std::size_t ssidBytes = record[kWifiRecordSsidLengthAt];
    const std::size_t passBytes = record[kWifiRecordPassLengthAt];
    return WifiCredentials::create(
        textAt(record, kWifiRecordHeaderBytes, ssidBytes),
        textAt(record, kWifiRecordHeaderBytes + ssidBytes, passBytes));
}

}  // namespace boot
