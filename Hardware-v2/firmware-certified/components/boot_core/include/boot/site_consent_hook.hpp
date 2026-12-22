// uses-cert: stamp-file GOLD 5B6D-FC7A-CD8F-C837
/// @file
/// The consent that comes from the release site.
#pragma once

#include <atomic>
#include <cstdint>
#include <string_view>

#include "boot/confirm_consent.hpp"
#include "boot/confirm_progress.hpp"
#include "boot/image_approval.hpp"
#include "boot/running_image.hpp"

namespace boot {

/// What the site has answered in this boot.
enum class SiteAnswer : std::uint8_t { NotAsked, Approved, Withheld };

/// Collaborators of the hook, which must outlive it.
// uses-cert: stamp GOLD FD88-373E-5E2E-213E
struct SiteConsentParts {
    /// Where the approval of the running image is read.
    const IImageApproval& approval;
    /// The consent the confirmation waits for, the one of the POST.
    IConfirmConsent& consent;
    /// Stage of the confirmation.
    ConfirmProgress& progress;
    /// Digest of the running image, the one the site is asked about.
    const IRunningImage& image;
};

/// Asks the site once per boot whether it approves the running image, and
/// gives the consent when it does. It asks only at the Ready stage: the image
/// is still on trial, the hour is matured, the checks are passed and the
/// network is up. A digest that cannot be read is Withheld, with no second
/// try in this boot. It confirms nothing. The confirm task runs it.
// uses-cert: stamp GOLD A40A-647B-B5B0-F6CC
class SiteConsentHook {
public:
    /// Binds the hook to its collaborators.
    explicit SiteConsentHook(SiteConsentParts parts) noexcept;

    /// Asks the site when this boot has not asked yet and the stage is Ready.
    void askOnceWhenReady();

    /// What the site has answered; NotAsked until it is asked.
    [[nodiscard]] SiteAnswer answer() const noexcept;

private:
    void keep(ApprovalVerdict verdict);

    SiteConsentParts parts_;
    std::atomic<SiteAnswer> answer_ = SiteAnswer::NotAsked;
};

/// Name of the answer in JSON.
[[nodiscard]] std::string_view siteAnswerName(SiteAnswer answer) noexcept;

}  // namespace boot
