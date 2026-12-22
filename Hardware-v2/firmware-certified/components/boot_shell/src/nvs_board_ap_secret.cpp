// uses-cert: stamp-file GOLD A71D-73F5-EEA4-E04C
/// @file
/// Reads the access point passphrase and checks its length.

#include "boot_shell/nvs_board_ap_secret.hpp"

#include <expected>
#include <string_view>

#include "boot/wifi_constants.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/nvs_read_only_session.hpp"
#include "boot_shell/passphrase_failure.hpp"
#include "boot_shell/shell_constants.hpp"
#include "boot_shell/wiped_text.hpp"
#include "core/secret.hpp"

namespace boot_shell {

namespace {

/// The stored text as a passphrase, when WPA2 takes it.
// uses-cert: stamp GOLD C1C7-D6AB-4F38-7911
std::expected<boot::BoardApPassphrase, boot::CredError> checked(
    std::string_view text) noexcept
{
    if (text.size() < boot::kWifiPassphraseMinBytes) {
        return std::unexpected(boot::CredError::PassphraseTooShort);
    }
    return boot::BoardApPassphrase::make(text).transform_error(
        [](core::SecretError) { return boot::CredError::PassphraseTooLong; });
}

}  // namespace

// uses-cert: stamp GOLD B534-1A95-95BC-18F3
NvsBoardApSecret::NvsBoardApSecret(IEspNvsApi& nvs) noexcept : nvs_(nvs) {}

std::expected<boot::BoardApPassphrase, boot::CredError>
// uses-cert: stamp GOLD CCCA-EECC-D39E-41EB
NvsBoardApSecret::read() const
{
    // A board never given a secret has neither the namespace nor the key.
    const auto session = nvs_.open(kBoardApNamespace, NvsAccess::ReadOnly);
    if (!session) {
        return std::unexpected(passphraseFailure(session.error()));
    }
    const NvsReadOnlySession guard(nvs_, *session);
    WipedText<kBoardApPassBufferBytes> buffer;
    const auto written = guard.readText(kBoardApPassKey, buffer.room());
    if (!written) {
        return std::unexpected(passphraseFailure(written.error()));
    }
    // The terminator the NVS read wrote is not part of the passphrase.
    return checked(std::string_view(buffer.room().data(), *written - 1));
}

}  // namespace boot_shell
