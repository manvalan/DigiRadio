// uses-cert: stamp-file GOLD D513-499E-BFA4-972A
/// @file
/// The question to the site until its yes, and the consent the yes gives.

#include "boot/site_consent_hook.hpp"

#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 1F2F-F54A-9C83-A59A
SiteConsentHook::SiteConsentHook(SiteConsentParts parts) noexcept
    : parts_(parts)
{
}

/// Ready already means an image on trial and a board that is connected: a
/// Valid image reads Confirmed, and the cycle publishes no Ready for a board
/// that is not connected. A digest that failed stays Withheld.
// uses-cert: stamp GOLD 8F76-BC92-FF53-0DA1
void SiteConsentHook::askUntilApproved()
{
    if (settled_ || parts_.progress.stage() != ConfirmStage::Ready) {
        return;
    }
    readDigestOnce();
    const auto& digest = *digest_;
    keep(digest ? parts_.approval.approvalOf(*digest)
                : ApprovalVerdict::Withheld);
}

/// The failure is kept like a digest: there is no second read.
// uses-cert: stamp GOLD 7609-DDB8-0344-A9E8
void SiteConsentHook::readDigestOnce()
{
    if (!digest_) {
        digest_ = parts_.image.appendedDigest();
    }
}

// uses-cert: stamp GOLD FD21-5AA2-246A-BB90
SiteAnswer SiteConsentHook::answer() const noexcept
{
    return answer_;
}

/// The first yes ends the questions, so that it can give the consent only
/// once, whatever happens to the consent afterwards.
// uses-cert: stamp GOLD 580B-A159-BDE3-3B15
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
// uses-cert: stamp GOLD F04B-7303-ED4B-DC47
void SiteConsentHook::give()
{
    const auto held = parts_.progress.hold();
    const bool given = parts_.consent.grantFromSite().has_value();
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
