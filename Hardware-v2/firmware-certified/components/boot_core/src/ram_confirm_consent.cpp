// uses-cert: stamp-file GOLD 2A8C-9613-FFB5-590B
/// @file
/// Consent in RAM: nothing is read from or written to storage.

#include "boot/ram_confirm_consent.hpp"

namespace boot {

// uses-cert: stamp GOLD 8430-8079-B321-FB04
ConfirmConsent RamConfirmConsent::consent() const
{
    return source() == ConsentSource::None ? ConfirmConsent::Withheld
                                           : ConfirmConsent::Granted;
}

// uses-cert: stamp GOLD B12B-DCAE-F722-CCE5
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

// uses-cert: stamp GOLD 6817-D523-7A8D-A522
ConsentScope RamConfirmConsent::scope() const
{
    return word_ == Word::SiteReleased ? ConsentScope::Release
                                       : ConsentScope::Trial;
}

// uses-cert: stamp GOLD E4D8-04E1-831E-F938
bool RamConfirmConsent::refusedByOwner() const
{
    return word_ == Word::OwnerRefused;
}

// uses-cert: stamp GOLD D915-79DC-F9C0-C1D1
std::expected<void, ConsentError> RamConfirmConsent::grant()
{
    word_ = Word::OwnerGranted;
    return {};
}

// uses-cert: stamp GOLD 4EF2-9B9E-A09A-9BE4
std::expected<void, ConsentError> RamConfirmConsent::followSite(
    std::optional<ConsentScope> scope)
{
    const Word wanted = siteWordOf(scope);
    Word found = word_.load();
    while (isSiteWord(found) && !word_.compare_exchange_weak(found, wanted)) {
    }
    if (found == Word::OwnerRefused) {
        return std::unexpected(ConsentError::RefusedByOwner);
    }
    return {};
}

// uses-cert: stamp GOLD 0835-B4FB-A4E2-DD04
RamConfirmConsent::Word RamConfirmConsent::siteWordOf(
    std::optional<ConsentScope> scope) noexcept
{
    if (!scope) {
        return Word::Unspoken;
    }
    return *scope == ConsentScope::Release ? Word::SiteReleased
                                           : Word::SiteGranted;
}

// uses-cert: stamp GOLD 4D62-336F-3FE9-1BC3
bool RamConfirmConsent::isSiteWord(Word word) noexcept
{
    return word == Word::Unspoken || word == Word::SiteGranted
           || word == Word::SiteReleased;
}

// uses-cert: stamp GOLD 4FF1-1D0E-5259-74E7
std::expected<void, ConsentError> RamConfirmConsent::withdraw()
{
    word_ = Word::OwnerRefused;
    return {};
}

}  // namespace boot
