// uses-cert: stamp-file GOLD D1A0-3AA4-D562-9F34
/// @file
/// Consent in RAM: nothing is read from or written to storage.

#include "boot/ram_confirm_consent.hpp"

namespace boot {

// uses-cert: stamp GOLD AA4E-6324-CC78-D661
ConfirmConsent RamConfirmConsent::consent() const
{
    return source() == ConsentSource::None ? ConfirmConsent::Withheld
                                           : ConfirmConsent::Granted;
}

// uses-cert: stamp GOLD 3A1C-4B9F-7EDF-764B
ConsentSource RamConfirmConsent::source() const
{
    const Word word = word_;
    if (word == Word::OwnerGranted) {
        return ConsentSource::Owner;
    }
    return word == Word::SiteGranted ? ConsentSource::Site
                                     : ConsentSource::None;
}

// uses-cert: stamp GOLD 3BFC-8F1E-3221-9EA4
std::expected<void, ConsentError> RamConfirmConsent::grant()
{
    word_ = Word::OwnerGranted;
    return {};
}

// uses-cert: stamp GOLD 9902-DBCD-AB9D-8F8E
std::expected<void, ConsentError> RamConfirmConsent::grantFromSite()
{
    Word found = Word::Unspoken;
    word_.compare_exchange_strong(found, Word::SiteGranted);
    if (found == Word::OwnerRefused) {
        return std::unexpected(ConsentError::RefusedByOwner);
    }
    return {};
}

// uses-cert: stamp GOLD B0A9-BF89-F16F-3FA3
std::expected<void, ConsentError> RamConfirmConsent::withdraw()
{
    word_ = Word::OwnerRefused;
    return {};
}

}  // namespace boot
