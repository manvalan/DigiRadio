// uses-cert: stamp-file GOLD DC8A-FBAF-520A-00B8
/// @file
/// Consent in RAM: nothing is read from or written to storage.

#include "boot/ram_confirm_consent.hpp"

namespace boot {

// uses-cert: stamp GOLD 7318-E32A-3186-64D5
ConfirmConsent RamConfirmConsent::consent() const
{
    return source() == ConsentSource::None ? ConfirmConsent::Withheld
                                           : ConfirmConsent::Granted;
}

// uses-cert: stamp GOLD E8DA-D0B1-5147-7044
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

// uses-cert: stamp GOLD 7AA5-5F94-E22D-FAA4
ConsentScope RamConfirmConsent::scope() const
{
    return word_ == Word::SiteReleased ? ConsentScope::Release
                                       : ConsentScope::Trial;
}

// uses-cert: stamp GOLD 9470-2C17-93CF-E947
std::expected<void, ConsentError> RamConfirmConsent::grant()
{
    word_ = Word::OwnerGranted;
    return {};
}

// uses-cert: stamp GOLD F5BB-64B2-3A48-C08C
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

// uses-cert: stamp GOLD D07E-B88B-6EFE-524B
RamConfirmConsent::Word RamConfirmConsent::siteWordOf(
    std::optional<ConsentScope> scope) noexcept
{
    if (!scope) {
        return Word::Unspoken;
    }
    return *scope == ConsentScope::Release ? Word::SiteReleased
                                           : Word::SiteGranted;
}

// uses-cert: stamp GOLD 61B1-E05A-B7A8-3DF1
bool RamConfirmConsent::isSiteWord(Word word) noexcept
{
    return word == Word::Unspoken || word == Word::SiteGranted
           || word == Word::SiteReleased;
}

// uses-cert: stamp GOLD 20EE-018B-E755-C6E6
std::expected<void, ConsentError> RamConfirmConsent::withdraw()
{
    word_ = Word::OwnerRefused;
    return {};
}

}  // namespace boot
