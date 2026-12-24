// uses-cert: stamp-file GOLD 9D08-3C80-E3AA-011A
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
#include "boot/release_version.hpp"
#include "boot/running_image.hpp"

namespace boot {

/// What the site has answered in this boot; Withheld is "no yes yet".
/// Released: the consent was given with the Release scope.
enum class SiteAnswer : std::uint8_t {
    NotAsked,
    Approved,
    Withheld,
    Released
};

/// The scope of the consent a verdict gives; none for Withheld. The only
/// translation between the two.
[[nodiscard]] std::optional<ConsentScope> scopeOf(
    ApprovalVerdict verdict) noexcept;

/// Collaborators of the hook, which must outlive it.
// uses-cert: stamp GOLD E69D-E6FE-90FA-3934
struct SiteConsentParts {
    /// Where the approval of the running image is read.
    const IImageApproval& approval;
    /// The consent the confirmation waits for, the one of the POST.
    IConfirmConsent& consent;
    /// Stage of the confirmation.
    ConfirmProgress& progress;
    /// Digest of the running image, the one the site is asked about.
    const IRunningImage& image;
    /// Version of the running image: a Test one is never Released.
    ReleaseVersion version;
};

/// Asks whether the site approves the running image until the answer is yes,
/// and gives the consent then, once: a consent taken back after that stays
/// taken back, and one the owner refused before it is not given. It asks
/// from the Asking stage on: the image is still on trial, the short window
/// is matured, the checks are passed and the network is up. A Released
/// verdict gives the Release scope only to a Clean version; a test image
/// gets Trial. The digest, a hash of the whole image, is read once; one that
/// cannot be read is Withheld for the rest of the boot. It confirms nothing.
/// The confirm task runs it.
// uses-cert: stamp GOLD 460D-33C7-6AE2-DA25
class SiteConsentHook {
public:
    /// Binds the hook to its collaborators.
    explicit SiteConsentHook(SiteConsentParts parts) noexcept;

    /// Asks the site from the Asking stage on, while no yes has been read.
    void askUntilApproved();

    /// What the site has answered; NotAsked until it is asked.
    [[nodiscard]] SiteAnswer answer() const noexcept;

private:
    void readDigestOnce();
    void keep(ApprovalVerdict verdict);
    void give(ConsentScope scope);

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
