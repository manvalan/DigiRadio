// uses-cert: stamp-file GOLD 88FB-54BA-6A3F-0080
/// @file
/// Reads the access point passphrase and checks its rules.

#include "boot_shell/nvs_board_ap_secret.hpp"

#include <expected>
#include <string_view>

#include "boot/wifi_credentials.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/nvs_read_only_session.hpp"
#include "boot_shell/passphrase_failure.hpp"
#include "boot_shell/shell_constants.hpp"
#include "boot_shell/wiped_text.hpp"

namespace boot_shell {

namespace {

/// What a failed NVS call means for the secret of the board.
// uses-cert: stamp GOLD 5139-97F7-9823-16D3
boot::ApSecretError secretFailure(EspCode code) noexcept
{
    const boot::CredError reason = passphraseFailure(code);
    if (reason == boot::CredError::PassphraseMissing) {
        return boot::ApSecretError::Missing;
    }
    if (reason == boot::CredError::PassphraseTooLong) {
        return boot::ApSecretError::Invalid;
    }
    return boot::ApSecretError::StoreUnavailable;
}

}  // namespace

// uses-cert: stamp GOLD 07B2-582A-805C-1C5B
NvsBoardApSecret::NvsBoardApSecret(IEspNvsApi& nvs) noexcept : nvs_(nvs) {}

std::expected<boot::BoardApPassphrase, boot::ApSecretError>
// uses-cert: stamp GOLD F3C2-A7A4-2B14-AF33
NvsBoardApSecret::read() const
{
    // A board never given a secret has neither the namespace nor the key.
    const auto session = nvs_.open(kBoardApNamespace, NvsAccess::ReadOnly);
    if (!session) {
        return std::unexpected(secretFailure(session.error()));
    }
    const NvsReadOnlySession guard(nvs_, *session);
    WipedText<kBoardApPassBufferBytes> buffer;
    const auto written = guard.readText(kBoardApPassKey, buffer.room());
    if (!written) {
        return std::unexpected(secretFailure(written.error()));
    }
    // The terminator the NVS read wrote is not part of the passphrase.
    const std::string_view text(buffer.room().data(), *written - 1);
    return boot::parseBoardApPassphrase(text);
}

}  // namespace boot_shell
