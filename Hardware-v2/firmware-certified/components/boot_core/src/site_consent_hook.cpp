// uses-cert: stamp-file GOLD 64CB-AA80-F874-5C81
/// @file
/// The question to the site until its yes, and the consent the yes gives.

#include "boot/site_consent_hook.hpp"

#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 1682-1C27-C114-9B79
SiteConsentHook::SiteConsentHook(SiteConsentParts parts) noexcept
    : parts_(parts)
{
}

/// Ready already means an image on trial and a board that is connected: a
/// Valid image reads Confirmed, and the cycle publishes no Ready for a board
/// that is not connected. A digest that failed stays Withheld.
// uses-cert: stamp GOLD 4ECA-3359-A036-EEB6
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
// uses-cert: stamp GOLD 223F-6E15-D152-B944
void SiteConsentHook::readDigestOnce()
{
    if (!digest_) {
        digest_ = parts_.image.appendedDigest();
    }
}

// uses-cert: stamp GOLD 7E3D-23F4-CCBA-6163
SiteAnswer SiteConsentHook::answer() const noexcept
{
    return answer_;
}

/// The first yes ends the questions, so that it can give the consent only
/// once, whatever happens to the consent afterwards.
// uses-cert: stamp GOLD 9372-FF75-C7D3-106B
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
// uses-cert: stamp GOLD D381-AD5D-ABDB-16A1
void SiteConsentHook::give()
{
    const auto held = parts_.progress.hold();
    const bool given = parts_.consent.grantFromSite().has_value();
    answer_ = given ? SiteAnswer::Approved : SiteAnswer::Withheld;
}

// uses-cert: stamp GOLD 12A9-D7D1-18F0-F9DE
std::string_view siteAnswerName(SiteAnswer answer) noexcept
{
    if (answer == SiteAnswer::Approved) {
        return kJsonSiteApproved;
    }
    return answer == SiteAnswer::Withheld ? kJsonSiteWithheld
                                          : kJsonSiteNotAsked;
}

}  // namespace boot
