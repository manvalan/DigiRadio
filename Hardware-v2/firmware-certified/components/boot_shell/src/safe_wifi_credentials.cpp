// uses-cert: stamp-file GOLD 5ACA-5F33-E371-A38E
/// @file
/// Reads the safe Wi-Fi keys and turns them into checked credentials.

#include "boot_shell/safe_wifi_credentials.hpp"

#include <array>
#include <cstddef>
#include <expected>
#include <string_view>

#include "boot/partition_constants.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/nvs_read_only_session.hpp"
#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

namespace {

/// Holds the stored values while they are read, and wipes them on exit, so
/// no copy of the passphrase stays in this task's stack.
// uses-cert: stamp GOLD 5746-B98E-895E-50A9
class CredentialBuffers {
public:
    /// Storage of the network name, terminator included.
    std::array<char, kSafeWifiSsidBufferBytes> ssid{};

    /// Storage of the passphrase, terminator included.
    std::array<char, kSafeWifiPassBufferBytes> pass{};

    /// Overwrites both buffers with zeros.
    // uses-cert: stamp GOLD 35E5-CAF3-C02E-AA98
    ~CredentialBuffers()
    {
        ssid.fill('\0');
        pass.fill('\0');
    }
};

/// Text held in a buffer, without the terminator the NVS read wrote.
// uses-cert: stamp GOLD 9857-06E3-7925-2192
std::string_view textIn(const char* buffer, std::size_t bytesWritten) noexcept
{
    return std::string_view(buffer, bytesWritten - 1);
}

/// Reason why the network name could not be read.
// uses-cert: stamp GOLD 9821-F805-CD0D-BB7C
boot::CredError ssidFailure(EspCode code) noexcept
{
    if (code == kEspErrNotFound) {
        return boot::CredError::SsidMissing;
    }
    if (code == kEspErrNvsInvalidLength) {
        return boot::CredError::SsidTooLong;
    }
    return boot::CredError::StoreUnavailable;
}

/// Reason why the passphrase could not be read.
// uses-cert: stamp GOLD 0D63-C193-FFCC-731A
boot::CredError passphraseFailure(EspCode code) noexcept
{
    if (code == kEspErrNotFound) {
        return boot::CredError::PassphraseMissing;
    }
    if (code == kEspErrNvsInvalidLength) {
        return boot::CredError::PassphraseTooLong;
    }
    return boot::CredError::StoreUnavailable;
}

}  // namespace

// uses-cert: stamp GOLD 3FE4-F104-E5CA-3450
SafeWifiCredentials::SafeWifiCredentials(IEspNvsApi& nvs) noexcept
    : nvs_(nvs)
{
}

std::expected<boot::WifiCredentials, boot::CredError>
// uses-cert: stamp GOLD 5C22-6FC5-9A68-7203
SafeWifiCredentials::read() const
{
    const auto session = nvs_.open(boot::kSafeWifiNamespace,
                                   NvsAccess::ReadOnly);
    if (!session) {
        return std::unexpected(boot::CredError::StoreUnavailable);
    }
    const NvsReadOnlySession guard(nvs_, *session);
    CredentialBuffers buffers;
    const auto ssid = guard.readText(boot::kSafeWifiSsidKey, buffers.ssid);
    if (!ssid) {
        return std::unexpected(ssidFailure(ssid.error()));
    }
    const auto pass = guard.readText(boot::kSafeWifiPassKey, buffers.pass);
    if (!pass) {
        return std::unexpected(passphraseFailure(pass.error()));
    }
    return boot::WifiCredentials::create(textIn(buffers.ssid.data(), *ssid),
                                         textIn(buffers.pass.data(), *pass));
}

}  // namespace boot_shell
