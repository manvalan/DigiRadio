// uses-cert: stamp-file GOLD FC9B-D4EF-17F8-133A
/// @file
/// Safe Wi-Fi credentials, read from NVS and checked into a value.
#pragma once

#include <expected>

#include "boot/wifi_credential_source.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/nvs_read_only_session.hpp"

namespace boot_shell {

/// Reads the network name and passphrase of the safe image from its NVS
/// namespace. The namespace is opened read-only and nothing is written.
// uses-cert: stamp GOLD 8D0D-3897-2AC7-444C
class SafeWifiCredentials final : public boot::IWifiCredentialSource {
public:
    /// Reads through the NVS seam, which must outlive the source.
    explicit SafeWifiCredentials(IEspNvsApi& nvs) noexcept;

    /// Valid credentials, or the reason why none are stored.
    [[nodiscard]] std::expected<boot::WifiCredentials, boot::CredError> read()
        const override;

private:
    IEspNvsApi& nvs_;
};

}  // namespace boot_shell
