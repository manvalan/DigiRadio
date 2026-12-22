// uses-cert: stamp-file GOLD 5DFC-8DA1-838A-C0C9
/// @file
/// One question to the site per boot, and the consent its yes gives.

#include "boot/site_consent_hook.hpp"

#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 6EEA-7236-342F-B264
SiteConsentHook::SiteConsentHook(SiteConsentParts parts) noexcept
    : parts_(parts)
{
}

/// Ready already means an image on trial and a board that is connected: a
/// Valid image reads Confirmed, and the cycle publishes no Ready for a board
/// that is not connected. The answer is kept: there is no second question,
/// and no second read of a digest that failed.
// uses-cert: stamp GOLD 36D4-4469-7447-D432
void SiteConsentHook::askOnceWhenReady()
{
    if (answer_ != SiteAnswer::NotAsked
        || parts_.progress.stage() != ConfirmStage::Ready) {
        return;
    }
    const auto digest = parts_.image.appendedDigest();
    keep(digest ? parts_.approval.approvalOf(*digest)
                : ApprovalVerdict::Withheld);
}

// uses-cert: stamp GOLD E5E8-3D90-09B1-BD09
SiteAnswer SiteConsentHook::answer() const noexcept
{
    return answer_;
}

/// The consent changes while the progress is held, as for the POST; the read
/// of the image and of the site are made before, so they never hold the route.
// uses-cert: stamp GOLD AFD1-9E3C-542D-30FE
void SiteConsentHook::keep(ApprovalVerdict verdict)
{
    const auto held = parts_.progress.hold();
    const bool given = verdict == ApprovalVerdict::Approved
                       && parts_.consent.grant().has_value();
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
