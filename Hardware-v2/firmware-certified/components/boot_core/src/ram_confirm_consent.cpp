// uses-cert: stamp-file GOLD 334A-B7CF-F91D-51CD
/// @file
/// Consent in RAM: nothing is read from or written to storage.

#include "boot/ram_confirm_consent.hpp"

namespace boot {

// uses-cert: stamp GOLD 4DCB-BE11-6F17-AC93
ConfirmConsent RamConfirmConsent::consent() const
{
    return source() == ConsentSource::None ? ConfirmConsent::Withheld
                                           : ConfirmConsent::Granted;
}

// uses-cert: stamp GOLD 39E1-A48E-1A09-A5C8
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

// uses-cert: stamp GOLD 811E-DCF9-8133-3081
ConsentScope RamConfirmConsent::scope() const
{
    return word_ == Word::SiteReleased ? ConsentScope::Release
                                       : ConsentScope::Trial;
}

// uses-cert: stamp GOLD 18C2-295F-7471-9FA9
std::expected<void, ConsentError> RamConfirmConsent::grant()
{
    word_ = Word::OwnerGranted;
    return {};
}

// uses-cert: stamp GOLD A40D-E466-7649-FA96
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

// uses-cert: stamp GOLD A48F-BE25-AC30-1303
std::expected<void, ConsentError> RamConfirmConsent::withdraw()
{
    word_ = Word::OwnerRefused;
    return {};
}

}  // namespace boot
