// uses-cert: stamp-file GOLD 35CB-A026-A0C9-6EC4
/// @file
/// The question to the site until its yes, and the consent the yes gives.

#include "boot/site_consent_hook.hpp"

#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 1666-1015-E8FE-2025
SiteConsentHook::SiteConsentHook(SiteConsentParts parts) noexcept
    : parts_(parts)
{
}

/// Asking or Ready already means an image on trial and a board that is
/// connected: a Valid image reads Confirmed, and the cycle publishes neither
/// for a board that is not connected. A digest that failed stays Withheld.
// uses-cert: stamp GOLD 476E-ED8B-4B67-CF57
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
// uses-cert: stamp GOLD 5A81-CE51-B6A0-F3AC
void SiteConsentHook::readDigestOnce()
{
    if (!digest_) {
        digest_ = parts_.image.appendedDigest();
    }
}

// uses-cert: stamp GOLD AB42-8D38-A3AD-1C88
SiteAnswer SiteConsentHook::answer() const noexcept
{
    return answer_;
}

/// The first yes ends the questions, so that it can give the consent only
/// once, whatever happens to the consent afterwards.
// uses-cert: stamp GOLD C9B1-A403-3F32-62F0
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
// uses-cert: stamp GOLD A810-24E5-FE42-996F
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

// uses-cert: stamp GOLD 7CDC-8488-D5E3-10AB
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

// uses-cert: stamp GOLD BD88-4BCC-B843-1BBA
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
