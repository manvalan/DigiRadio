// uses-cert: stamp-file GOLD 74AC-A87A-41C3-E724
/// @file
/// The question to the site until the confirmation, and the consent that
/// follows its answer.

#include "boot/site_consent_hook.hpp"

#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 4576-98B2-1A4E-4142
SiteConsentHook::SiteConsentHook(SiteConsentParts parts) noexcept
    : parts_(parts)
{
}

/// The answer is read at every step of the trial, so that the window it
/// leads to can be shown before the consent; the consent is given only from
/// Asking on. Asking or Ready already means an image on trial and a board
/// that is connected. A digest that failed stays Withheld.
// uses-cert: stamp GOLD D8FA-EBC4-8E78-8900
void SiteConsentHook::followSite()
{
    const ConfirmStage stage = parts_.progress.stage();
    if (stage == ConfirmStage::Confirmed) {
        return;
    }
    readDigestOnce();
    const auto& digest = *digest_;
    const ApprovalVerdict verdict = digest
                                        ? parts_.approval.approvalOf(*digest)
                                        : ApprovalVerdict::Withheld;
    foreseen_ = allowedScope(verdict).value_or(ConsentScope::Trial);
    if (stage == ConfirmStage::Asking || stage == ConfirmStage::Ready) {
        keep(verdict);
    }
}

// uses-cert: stamp GOLD 0D4B-6993-AE1C-21E6
ConsentScope SiteConsentHook::foreseenScope() const noexcept
{
    return foreseen_;
}

/// The owner's consent is never changed by the site, so it shows its own.
// uses-cert: stamp GOLD E7CF-FF2E-1070-0E42
ConsentScope shownScope(const IConfirmConsent& consent, ConsentScope foreseen)
{
    if (consent.source() == ConsentSource::Owner
        || consent.scope() == ConsentScope::Release) {
        return consent.scope();
    }
    return foreseen;
}

/// The failure is kept like a digest: there is no second read.
// uses-cert: stamp GOLD 4FB9-1DD3-9FFC-9574
void SiteConsentHook::readDigestOnce()
{
    if (!digest_) {
        digest_ = parts_.image.appendedDigest();
    }
}

// uses-cert: stamp GOLD D67C-0308-194C-3371
SiteAnswer SiteConsentHook::answer() const noexcept
{
    return answer_;
}

/// The consent is written only when the scope the site allows changes, so a
/// steady answer writes once, and a consent the owner took back is not
/// written over.
// uses-cert: stamp GOLD 0CFD-3BF9-6BAC-8570
void SiteConsentHook::keep(ApprovalVerdict verdict)
{
    const auto scope = allowedScope(verdict);
    if (scope == followed_) {
        answer_ = answerOf(scope);
        return;
    }
    give(scope);
}

/// A test image, or a release taken back in this boot, gets Trial.
// uses-cert: stamp GOLD 94A5-6F48-3181-FFB8
std::optional<ConsentScope> SiteConsentHook::allowedScope(
    ApprovalVerdict verdict) const noexcept
{
    const auto scope = scopeOf(verdict);
    if (scope == ConsentScope::Release
        && (releaseDropped_ || !parts_.version.allowsRelease())) {
        return ConsentScope::Trial;
    }
    return scope;
}

/// The consent changes while the progress is held, as for the POST; the read
/// of the image and of the site are made before, so they never hold the route.
// uses-cert: stamp GOLD E460-9F95-9619-D0FA
void SiteConsentHook::give(std::optional<ConsentScope> scope)
{
    const auto held = parts_.progress.hold();
    const bool given = parts_.consent.followSite(scope).has_value();
    if (!given) {
        answer_ = SiteAnswer::Withheld;
        return;
    }
    releaseDropped_ = releaseDropped_
                      || (followed_ == ConsentScope::Release
                          && scope != ConsentScope::Release);
    followed_ = scope;
    answer_ = answerOf(scope);
}

// uses-cert: stamp GOLD E38A-210F-6677-0C27
SiteAnswer answerOf(std::optional<ConsentScope> scope) noexcept
{
    if (!scope) {
        return SiteAnswer::Withheld;
    }
    return *scope == ConsentScope::Release ? SiteAnswer::Released
                                           : SiteAnswer::Approved;
}

// uses-cert: stamp GOLD 68D8-7F83-B457-DED9
std::optional<ConsentScope> scopeOf(ApprovalVerdict verdict) noexcept
{
    switch (verdict) {
    case ApprovalVerdict::Approved:
        return ConsentScope::Trial;
    case ApprovalVerdict::Released:
        return ConsentScope::Release;
    default:
        return std::nullopt;
    }
}

// uses-cert: stamp GOLD 6021-2F2B-1ABB-78AA
std::string_view siteAnswerName(SiteAnswer answer) noexcept
{
    if (answer == SiteAnswer::Approved) {
        return kJsonSiteApproved;
    }
    if (answer == SiteAnswer::Released) {
        return kJsonSiteReleased;
    }
    return answer == SiteAnswer::Withheld ? kJsonSiteWithheld
                                          : kJsonSiteNotAsked;
}

}  // namespace boot
