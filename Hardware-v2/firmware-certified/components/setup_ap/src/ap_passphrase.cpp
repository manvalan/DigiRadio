// uses-cert: stamp-file GOLD D176-07ED-274D-51E8
/// @file
/// Length check of the access point passphrase.

#include "setup_ap/ap_passphrase.hpp"

#include <utility>

namespace setup_ap {

// uses-cert: stamp GOLD D9F9-A86B-01DC-4D12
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

// uses-cert: stamp GOLD 0A5D-126B-D239-CE12
ApPassphrase::ApPassphrase(boot::BoardApPassphrase secret) noexcept
    : secret_(std::move(secret))
{
}

// uses-cert: stamp GOLD 0A3E-49BB-E67E-AEC8
const boot::BoardApPassphrase& ApPassphrase::secret() const noexcept
{
    return secret_;
}

}  // namespace setup_ap
