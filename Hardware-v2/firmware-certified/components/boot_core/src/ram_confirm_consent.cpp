// uses-cert: stamp-file GOLD 7F73-02F0-4DB5-4AA0
/// @file
/// Consent in RAM: nothing is read from or written to storage.

#include "boot/ram_confirm_consent.hpp"

namespace boot {

// uses-cert: stamp GOLD D1DD-2F0E-9C57-23F3
ConfirmConsent RamConfirmConsent::consent() const
{
    return source() == ConsentSource::None ? ConfirmConsent::Withheld
                                           : ConfirmConsent::Granted;
}

// uses-cert: stamp GOLD 8D24-F444-0EA7-A60D
ConsentSource RamConfirmConsent::source() const
{
    const Word word = word_;
    if (word == Word::OwnerGranted) {
        return ConsentSource::Owner;
    }
    return word == Word::SiteGranted ? ConsentSource::Site
                                     : ConsentSource::None;
}

// uses-cert: stamp GOLD 22D7-999F-6C35-E8EC
std::expected<void, ConsentError> RamConfirmConsent::grant()
{
    word_ = Word::OwnerGranted;
    return {};
}

// uses-cert: stamp GOLD 9EF8-62D7-0BA6-203D
std::expected<void, ConsentError> RamConfirmConsent::grantFromSite()
{
    Word found = Word::Unspoken;
    word_.compare_exchange_strong(found, Word::SiteGranted);
    if (found == Word::OwnerRefused) {
        return std::unexpected(ConsentError::RefusedByOwner);
    }
    return {};
}

// uses-cert: stamp GOLD C6A0-5079-683F-83E7
std::expected<void, ConsentError> RamConfirmConsent::withdraw()
{
    word_ = Word::OwnerRefused;
    return {};
}

}  // namespace boot
