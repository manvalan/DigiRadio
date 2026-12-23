// uses-cert: stamp-file GOLD E356-1AED-5CFC-A37F
/// @file
/// Length check of the access point passphrase.

#include "setup_ap/ap_passphrase.hpp"

#include <utility>

namespace setup_ap {

// uses-cert: stamp GOLD 3CAF-F678-2645-35C0
std::expected<ApPassphrase, ApPassphraseError> ApPassphrase::make(
    std::string_view text) noexcept
{
    if (text.size() < boot::kWifiPassphraseMinBytes) {
        return std::unexpected(ApPassphraseError::TooShort);
    }
    auto secret = boot::BoardApPassphrase::make(text);
    if (!secret) {
        return std::unexpected(ApPassphraseError::TooLong);
    }
    return ApPassphrase{std::move(*secret)};
}

// uses-cert: stamp GOLD 704F-C973-A402-2B8C
ApPassphrase::ApPassphrase(boot::BoardApPassphrase secret) noexcept
    : secret_(std::move(secret))
{
}

// uses-cert: stamp GOLD 319A-2C83-10CB-D160
const boot::BoardApPassphrase& ApPassphrase::secret() const noexcept
{
    return secret_;
}

}  // namespace setup_ap
