// uses-cert: stamp-file GOLD 40E0-3D36-4DE2-8331
/// @file
/// Consent in RAM: nothing is read from or written to storage.

#include "boot/ram_confirm_consent.hpp"

namespace boot {

// uses-cert: stamp GOLD 878A-C9A5-D94C-2BC6
ConfirmConsent RamConfirmConsent::consent() const
{
    return word_ == Word::Granted ? ConfirmConsent::Granted
                                  : ConfirmConsent::Withheld;
}

// uses-cert: stamp GOLD 034F-0E94-C958-4B6F
std::expected<void, ConsentError> RamConfirmConsent::grant()
{
    word_ = Word::Granted;
    return {};
}

// uses-cert: stamp GOLD B0E6-0A54-4AFF-D468
std::expected<void, ConsentError> RamConfirmConsent::grantFromSite()
{
    Word found = Word::Unspoken;
    word_.compare_exchange_strong(found, Word::Granted);
    if (found == Word::Refused) {
        return std::unexpected(ConsentError::RefusedByOwner);
    }
    return {};
}

// uses-cert: stamp GOLD 5477-6450-5741-1750
std::expected<void, ConsentError> RamConfirmConsent::withdraw()
{
    word_ = Word::Refused;
    return {};
}

}  // namespace boot
