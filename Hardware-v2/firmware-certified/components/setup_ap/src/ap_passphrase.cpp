// uses-cert: stamp-file GOLD 861C-D56D-45AC-026F
/// @file
/// Length check of the access point passphrase.

#include "setup_ap/ap_passphrase.hpp"

#include <utility>

namespace setup_ap {

// uses-cert: stamp GOLD 300E-72B0-9EB3-5E9D
std::expected<ApPassphrase, ApPassphraseError> ApPassphrase::make(
    std::string_view text) noexcept
{
    if (text.size() < boot::kWifiPassphraseMinBytes) {
        return std::unexpected(ApPassphraseError::TooShort);
    }
    auto secret = ApSecret::make(text);
    if (!secret) {
        return std::unexpected(ApPassphraseError::TooLong);
    }
    return ApPassphrase{std::move(*secret)};
}

// uses-cert: stamp GOLD 773D-7B8D-32C2-DEF3
ApPassphrase::ApPassphrase(ApSecret secret) noexcept
    : secret_(std::move(secret))
{
}

// uses-cert: stamp GOLD 542B-3EE8-BD81-0E83
const ApSecret& ApPassphrase::secret() const noexcept
{
    return secret_;
}

}  // namespace setup_ap
