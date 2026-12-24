// uses-cert: stamp-file GOLD 51A9-46B8-3593-D440
/// @file
/// Credential source that tries one source and then another.
#pragma once

#include <expected>

#include "boot/wifi_credential_source.hpp"
#include "boot/wifi_credentials.hpp"

namespace boot {

/// Asks the first source; when it has no valid credentials, for whatever
/// reason, asks the second and gives its answer, errors included. The
/// production credentials go first and the safe ones are the last resort.
// uses-cert: stamp GOLD 8457-7257-B733-7721
class FallbackCredentialSource final : public IWifiCredentialSource {
public:
    /// Both sources must outlive this one.
    FallbackCredentialSource(const IWifiCredentialSource& first,
                             const IWifiCredentialSource& second) noexcept;

    /// The credentials of the first source that has valid ones.
    [[nodiscard]] std::expected<WifiCredentials, CredError> read()
        const override;

private:
    const IWifiCredentialSource& first_;
    const IWifiCredentialSource& second_;
};

}  // namespace boot
