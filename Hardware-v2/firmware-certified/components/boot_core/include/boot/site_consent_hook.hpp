// uses-cert: stamp-file GOLD 9E06-3DB3-9424-FF8D
/// @file
/// The consent that comes from the release site.
#pragma once

#include <atomic>
#include <cstdint>
#include <expected>
#include <optional>
#include <string_view>

#include "boot/confirm_consent.hpp"
#include "boot/confirm_progress.hpp"
#include "boot/image_approval.hpp"
#include "boot/running_image.hpp"

namespace boot {

/// What the site has answered in this boot; Withheld is "no yes yet".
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

/// Asks whether the site approves the running image until the answer is yes,
/// and gives the consent then, once: a consent taken back after that stays
/// taken back, and one the owner refused before it is not given. It asks
/// only at the Ready stage: the image is still on trial, the hour is matured,
/// the checks are passed and the network is up. The digest, a hash of the
/// whole image, is read once; one that cannot be read is Withheld for the
/// rest of the boot. It confirms nothing. The confirm task runs it.
// uses-cert: stamp GOLD CA40-7ECD-86FD-4D26
class SiteConsentHook {
public:
    /// Binds the hook to its collaborators.
    explicit SiteConsentHook(SiteConsentParts parts) noexcept;

    /// Asks the site when the stage is Ready and no yes has been read yet.
    void askUntilApproved();

    /// What the site has answered; NotAsked until it is asked.
    [[nodiscard]] SiteAnswer answer() const noexcept;

private:
    void readDigestOnce();
    void keep(ApprovalVerdict verdict);
    void give();

    SiteConsentParts parts_;
    std::atomic<SiteAnswer> answer_ = SiteAnswer::NotAsked;
    /// What the one read of the digest gave; empty before it.
    std::optional<std::expected<core::Sha256Digest, BootError>> digest_;
    /// Set once there is nothing left to ask in this boot.
    bool settled_ = false;
};

/// Name of the answer in JSON.
[[nodiscard]] std::string_view siteAnswerName(SiteAnswer answer) noexcept;

}  // namespace boot
