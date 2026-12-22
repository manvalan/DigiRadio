// uses-cert: stamp-file GOLD D086-C977-222B-0B3A
/// @file
/// One question to the site per boot, and the consent its yes gives.

#include "boot/site_consent_hook.hpp"

#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 2687-8258-09A6-D2F5
SiteConsentHook::SiteConsentHook(SiteConsentParts parts,
                                 const core::Sha256Digest& image) noexcept
    : parts_(parts), image_(image)
{
}

/// Ready already means an image on trial and a board that is connected: a
/// Valid image reads Confirmed, and the cycle publishes no Ready for a board
/// that is not connected. The answer is kept: there is no second question.
// uses-cert: stamp GOLD 1EC9-A884-ED62-F070
void SiteConsentHook::askOnceWhenReady()
{
    if (answer_ != SiteAnswer::NotAsked
        || parts_.progress.stage() != ConfirmStage::Ready) {
        return;
    }
    keep(parts_.approval.approvalOf(image_));
}

// uses-cert: stamp GOLD ED0D-EC8C-D90A-ECD8
SiteAnswer SiteConsentHook::answer() const noexcept
{
    return answer_;
}

/// The consent changes while the progress is held, as for the POST; the read
/// of the site is made before, so it never holds the route.
// uses-cert: stamp GOLD EA34-0E93-72EA-8043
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
