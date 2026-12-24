// uses-cert: stamp-file GOLD E536-09BA-AAF8-8034
/// @file
/// Consent in RAM: nothing is read from or written to storage.

#include "boot/ram_confirm_consent.hpp"

namespace boot {

// uses-cert: stamp GOLD 9897-95BC-8172-D7C1
ConfirmConsent RamConfirmConsent::consent() const
{
    return source() == ConsentSource::None ? ConfirmConsent::Withheld
                                           : ConfirmConsent::Granted;
}

// uses-cert: stamp GOLD 70BC-F9E8-29A1-2CEE
ConsentSource RamConfirmConsent::source() const
{
    const Word word = word_;
    if (word == Word::OwnerGranted) {
        return ConsentSource::Owner;
    }
    return word == Word::SiteGranted || word == Word::SiteReleased
               ? ConsentSource::Site
               : ConsentSource::None;
}

// uses-cert: stamp GOLD 8E50-3BF2-1014-8D53
ConsentScope RamConfirmConsent::scope() const
{
    return word_ == Word::SiteReleased ? ConsentScope::Release
                                       : ConsentScope::Trial;
}

// uses-cert: stamp GOLD 086B-EDBC-B3E9-70E9
std::expected<void, ConsentError> RamConfirmConsent::grant()
{
    word_ = Word::OwnerGranted;
    return {};
}

// uses-cert: stamp GOLD 97AE-2153-25D3-7108
std::expected<void, ConsentError> RamConfirmConsent::grantFromSite(
    ConsentScope scope)
{
    Word found = Word::Unspoken;
    const Word given = scope == ConsentScope::Release ? Word::SiteReleased
                                                      : Word::SiteGranted;
    word_.compare_exchange_strong(found, given);
    if (found == Word::OwnerRefused) {
        return std::unexpected(ConsentError::RefusedByOwner);
    }
    return {};
}

// uses-cert: stamp GOLD 2B7B-A22B-9E8B-41F8
std::expected<void, ConsentError> RamConfirmConsent::withdraw()
{
    word_ = Word::OwnerRefused;
    return {};
}

}  // namespace boot
