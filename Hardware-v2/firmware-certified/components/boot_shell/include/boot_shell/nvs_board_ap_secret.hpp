// uses-cert: stamp-file GOLD 72B9-BA94-0810-0EE4
/// @file
/// The access point passphrase of the board, read from NVS.
#pragma once

#include <expected>

#include "boot/board_ap_secret.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot_shell/esp_nvs_api.hpp"

namespace boot_shell {

/// Reads the passphrase from its NVS namespace. The namespace is opened
/// read-only: this firmware never writes the secret.
// uses-cert: stamp GOLD 5787-22AB-BE0D-2794
class NvsBoardApSecret final : public boot::IBoardApSecret {
public:
    /// Reads through the NVS seam, which must outlive the source.
    explicit NvsBoardApSecret(IEspNvsApi& nvs) noexcept;

    /// The stored passphrase, or the reason why there is none to use.
    [[nodiscard]] std::expected<boot::BoardApPassphrase, boot::CredError>
    read() const override;

private:
    IEspNvsApi& nvs_;
};

}  // namespace boot_shell
