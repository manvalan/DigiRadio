// uses-cert: stamp-file GOLD 72B1-5A35-9DEB-2973
/// @file
/// The question to the site until the confirmation, and the consent that
/// follows its answer.

#include "boot/site_consent_hook.hpp"

#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD F1C8-2986-DB9D-9DF7
SiteConsentHook::SiteConsentHook(SiteConsentParts parts) noexcept
    : parts_(parts)
{
}

/// Asking or Ready already means an image on trial and a board that is
/// connected: a Valid image reads Confirmed, and the cycle publishes neither
/// for a board that is not connected. A digest that failed stays Withheld.
// uses-cert: stamp GOLD 22A1-813B-5D2E-0112
void SiteConsentHook::followSite()
{
    const ConfirmStage stage = parts_.progress.stage();
    if (stage != ConfirmStage::Asking && stage != ConfirmStage::Ready) {
        return;
    }
    readDigestOnce();
    const auto& digest = *digest_;
    keep(digest ? parts_.approval.approvalOf(*digest)
                : ApprovalVerdict::Withheld);
}

/// The failure is kept like a digest: there is no second read.
// uses-cert: stamp GOLD 5F1A-9D1A-6568-6801
void SiteConsentHook::readDigestOnce()
{
    if (!digest_) {
        digest_ = parts_.image.appendedDigest();
    }
}

// uses-cert: stamp GOLD 386F-859E-80C8-3CED
SiteAnswer SiteConsentHook::answer() const noexcept
{
    return answer_;
}

/// The consent is written only when the scope the site allows changes, so a
/// steady answer writes once, and a consent the owner took back is not
/// written over.
// uses-cert: stamp GOLD B60E-B6C5-115F-19A0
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
// uses-cert: stamp GOLD E55E-BCA7-1FA0-0B66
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
// uses-cert: stamp GOLD 5918-4E7A-8D04-6C8F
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
