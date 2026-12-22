// uses-cert: stamp-file GOLD AF1A-D56B-8F18-704B
/// @file
/// The access point passphrase of the board, read from NVS.
#pragma once

#include <expected>

#include "boot/board_ap_secret.hpp"
#include "boot_shell/esp_nvs_api.hpp"

namespace boot_shell {

/// Reads the passphrase from its NVS namespace. The namespace is opened
/// read-only: this firmware never writes the secret.
// uses-cert: stamp GOLD 8CBD-2780-FDF1-3DD5
class NvsBoardApSecret final : public boot::IBoardApSecret {
public:
    /// Reads through the NVS seam, which must outlive the source.
    explicit NvsBoardApSecret(IEspNvsApi& nvs) noexcept;

    /// The stored passphrase, or the reason why there is none to use.
    [[nodiscard]] std::expected<boot::BoardApPassphrase, boot::ApSecretError>
    read() const override;

private:
    IEspNvsApi& nvs_;
};

}  // namespace boot_shell
