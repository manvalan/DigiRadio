// uses-cert: stamp-file GOLD F1EF-0494-2458-AB58
/// @file
/// The question to the site until its yes, and the consent the yes gives.

#include "boot/site_consent_hook.hpp"

#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 691B-25C6-C0BA-6E7A
SiteConsentHook::SiteConsentHook(SiteConsentParts parts) noexcept
    : parts_(parts)
{
}

/// Asking or Ready already means an image on trial and a board that is
/// connected: a Valid image reads Confirmed, and the cycle publishes neither
/// for a board that is not connected. A digest that failed stays Withheld.
// uses-cert: stamp GOLD CEA6-73F2-2D82-DC3E
void SiteConsentHook::askUntilApproved()
{
    const ConfirmStage stage = parts_.progress.stage();
    if (settled_
        || (stage != ConfirmStage::Asking && stage != ConfirmStage::Ready)) {
        return;
    }
    readDigestOnce();
    const auto& digest = *digest_;
    keep(digest ? parts_.approval.approvalOf(*digest)
                : ApprovalVerdict::Withheld);
}

/// The failure is kept like a digest: there is no second read.
// uses-cert: stamp GOLD 73D7-0F2D-A3DB-59ED
void SiteConsentHook::readDigestOnce()
{
    if (!digest_) {
        digest_ = parts_.image.appendedDigest();
    }
}

// uses-cert: stamp GOLD A589-54F7-9C2B-7688
SiteAnswer SiteConsentHook::answer() const noexcept
{
    return answer_;
}

/// The first yes ends the questions, so that it can give the consent only
/// once, whatever happens to the consent afterwards.
// uses-cert: stamp GOLD D373-7927-93E1-9282
void SiteConsentHook::keep(ApprovalVerdict verdict)
{
    const auto scope = scopeOf(verdict);
    if (!scope) {
        answer_ = SiteAnswer::Withheld;
        return;
    }
    settled_ = true;
    give(parts_.version.allowsRelease() ? *scope : ConsentScope::Trial);
}

/// The consent changes while the progress is held, as for the POST; the read
/// of the image and of the site are made before, so they never hold the route.
// uses-cert: stamp GOLD 1AC3-3C5D-AE98-8F5B
void SiteConsentHook::give(ConsentScope scope)
{
    const auto held = parts_.progress.hold();
    const bool given = parts_.consent.grantFromSite(scope).has_value();
    if (!given) {
        answer_ = SiteAnswer::Withheld;
        return;
    }
    answer_ = scope == ConsentScope::Release ? SiteAnswer::Released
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
