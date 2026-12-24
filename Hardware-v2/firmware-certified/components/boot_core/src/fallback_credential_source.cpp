// uses-cert: stamp-file GOLD 4E0C-8D8A-615A-343B
/// @file
/// Fallback credential source: the first answer that is valid, else the last.

#include "boot/fallback_credential_source.hpp"

namespace boot {

// uses-cert: stamp GOLD B02B-0838-B919-2E55
FallbackCredentialSource::FallbackCredentialSource(
    const IWifiCredentialSource& first,
    const IWifiCredentialSource& second) noexcept
    : first_(first), second_(second)
{
}

// uses-cert: stamp GOLD 77CA-99D5-A510-FA01
std::expected<WifiCredentials, CredError> FallbackCredentialSource::read()
    const
{
    auto credentials = first_.read();
    if (credentials) {
        return credentials;
    }
    return second_.read();
}

}  // namespace boot
