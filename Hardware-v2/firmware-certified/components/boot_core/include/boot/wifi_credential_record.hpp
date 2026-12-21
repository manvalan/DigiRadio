// uses-cert: stamp-file GOLD 39A9-80F0-64F9-6631
/// @file
/// Stored form of the Wi-Fi credentials: one record, written whole.
#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include "boot/wifi_credentials.hpp"

namespace boot {

/// The record of the credentials: version, the length of the network name, the
/// length of the passphrase, then the name and the passphrase. The vector holds
/// the passphrase in clear: the caller erases it after the write.
[[nodiscard]] std::vector<std::uint8_t> encodeWifiCredentials(
    const WifiCredentials& credentials);

/// The credentials of a record. A record of another version, of a length that
/// does not match its header, or whose values the credential rules refuse, is
/// reported as StoreUnavailable or with the rule that refused it.
[[nodiscard]] std::expected<WifiCredentials, CredError> decodeWifiCredentials(
    std::span<const std::uint8_t> record);

}  // namespace boot
