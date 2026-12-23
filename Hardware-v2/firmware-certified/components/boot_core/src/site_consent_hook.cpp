// uses-cert: stamp-file GOLD 5230-CF05-938F-C3DE
/// @file
/// The question to the site until its yes, and the consent the yes gives.

#include "boot/site_consent_hook.hpp"

#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD AB39-E35D-9A30-BFE1
SiteConsentHook::SiteConsentHook(SiteConsentParts parts) noexcept
    : parts_(parts)
{
}

/// Ready already means an image on trial and a board that is connected: a
/// Valid image reads Confirmed, and the cycle publishes no Ready for a board
/// that is not connected. A digest that failed is not read again.
// uses-cert: stamp GOLD 63D1-97FE-FF9A-A0E7
void SiteConsentHook::askOnceWhenReady()
{
    if (settled_ || parts_.progress.stage() != ConfirmStage::Ready) {
        return;
    }
    const auto digest = parts_.image.appendedDigest();
    if (!digest) {
        settled_ = true;
        answer_ = SiteAnswer::Withheld;
        return;
    }
    keep(parts_.approval.approvalOf(*digest));
}

// uses-cert: stamp GOLD 34F6-52B4-84B3-9E85
SiteAnswer SiteConsentHook::answer() const noexcept
{
    return answer_;
}

/// The first yes ends the questions, so that it can give the consent only
/// once, whatever happens to the consent afterwards.
// uses-cert: stamp GOLD A2AD-ED8B-9BDF-39EC
void SiteConsentHook::keep(ApprovalVerdict verdict)
{
    if (verdict != ApprovalVerdict::Approved) {
        answer_ = SiteAnswer::Withheld;
        return;
    }
    settled_ = true;
    give();
}

/// The consent changes while the progress is held, as for the POST; the read
/// of the image and of the site are made before, so they never hold the route.
// uses-cert: stamp GOLD E317-E776-DA57-97C0
void SiteConsentHook::give()
{
    const auto held = parts_.progress.hold();
    const bool given = parts_.consent.grant().has_value();
    answer_ = given ? SiteAnswer::Approved : SiteAnswer::Withheld;
}

// uses-cert: stamp GOLD 7BB7-9F54-342A-388A
std::string_view siteAnswerName(SiteAnswer answer) noexcept
{
    if (answer == SiteAnswer::Approved) {
        return kJsonSiteApproved;
    }
    return answer == SiteAnswer::Withheld ? kJsonSiteWithheld
                                          : kJsonSiteNotAsked;
}

}  // namespace boot
