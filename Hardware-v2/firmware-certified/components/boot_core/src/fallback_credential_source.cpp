// uses-cert: stamp-file GOLD F3AF-E8A5-2A0C-74A4
/// @file
/// Fallback credential source: the first answer that is valid, else the last.

#include "boot/fallback_credential_source.hpp"

namespace boot {

// uses-cert: stamp GOLD F461-9558-B32F-F722
FallbackCredentialSource::FallbackCredentialSource(
    const IWifiCredentialSource& first,
    const IWifiCredentialSource& second) noexcept
    : first_(first), second_(second)
{
}

// uses-cert: stamp GOLD FCAD-CC06-596B-B18A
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
