// uses-cert: stamp-file GOLD 4D82-FF92-07DE-F7E2
/// @file
/// Wi-Fi credentials record: encode whole, decode checked.

#include "boot/wifi_credential_record.hpp"

#include <string_view>

#include "boot/wifi_record_constants.hpp"

namespace boot {

namespace {

/// Appends the bytes of the text.
// uses-cert: stamp GOLD DDBD-40F3-46A8-5941
void append(std::vector<std::uint8_t>& record, std::string_view text)
{
    record.insert(record.end(), text.begin(), text.end());
}

/// Text of the given length at the offset of the record.
// uses-cert: stamp GOLD 7002-D286-4AD1-5EF7
std::string_view textAt(std::span<const std::uint8_t> record,
                        std::size_t offset, std::size_t length)
{
    return std::string_view(
        reinterpret_cast<const char*>(record.data()) + offset, length);
}

/// True when the record has the header, the version of this firmware, and
/// exactly the bytes the two lengths announce.
// uses-cert: stamp GOLD 54F9-27DE-B3E6-BDA0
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

// uses-cert: stamp GOLD 86D1-DFD6-171E-7C3B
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

// uses-cert: stamp GOLD 7348-7C10-7473-C12C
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
