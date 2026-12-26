// uses-cert: stamp-file GOLD 7D4D-9183-F90D-D2B5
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

/// What the site answers now in this boot; Withheld is "no yes". Released:
/// the consent in force has the Release scope.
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
// uses-cert: stamp GOLD 6399-0591-2127-3740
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

/// Asks whether the site approves the running image at every step until the
/// image is confirmed, and makes the consent follow the answer: a yes gives
/// it, a release raises it to the Release scope, a withdrawal takes it back.
/// The owner's word is never changed: a consent the owner took back stays
/// taken back. It asks from the Asking stage on: the image is still on
/// trial, the short window is matured, the checks are passed and the network
/// is up. A Released verdict gives the Release scope only to a Clean
/// version, and only once in a boot: a release taken back is not given
/// again before the next boot. A test image gets Trial. The digest, a hash
/// of the whole image, is read once; one that cannot be read is Withheld for
/// the rest of the boot. It confirms nothing.
/// The confirm task runs it.
// uses-cert: stamp GOLD 4662-9853-ADE2-3CAF
class SiteConsentHook {
public:
    /// Binds the hook to its collaborators.
    explicit SiteConsentHook(SiteConsentParts parts) noexcept;

    /// Asks the site from the Asking stage on, until the confirmation.
    void followSite();

    /// What the site has answered; NotAsked until it is asked.
    [[nodiscard]] SiteAnswer answer() const noexcept;

    /// The scope the last answer of the site leads to, read at every step of
    /// the trial, before the consent too; Trial without a yes. Only shown.
    [[nodiscard]] ConsentScope foreseenScope() const noexcept;

private:
    void readDigestOnce();
    void keep(ApprovalVerdict verdict);
    void give(std::optional<ConsentScope> scope);
    [[nodiscard]] std::optional<ConsentScope> allowedScope(
        ApprovalVerdict verdict) const noexcept;

    SiteConsentParts parts_;
    std::atomic<SiteAnswer> answer_ = SiteAnswer::NotAsked;
    /// What the one read of the digest gave; empty before it.
    std::optional<std::expected<core::Sha256Digest, BootError>> digest_;
    /// The scope last given to the consent; empty while none is.
    std::optional<ConsentScope> followed_;
    /// Set when a Release scope was taken back: not given again this boot.
    bool releaseDropped_ = false;
    /// The scope of the last answer, given or not. Written and read on the
    /// confirm task only (followSite and the judge of the cycle), so it
    /// needs no atomic.
    ConsentScope foreseen_ = ConsentScope::Trial;
};

/// The scope whose window is shown for the trial: Trial after a no of the
/// owner, the consent's when the owner gave it or it is Release, else the
/// one the site leads to. It decides nothing.
[[nodiscard]] ConsentScope shownScope(const IConfirmConsent& consent,
                                      ConsentScope foreseen);

/// The answer that a consent of this scope tells; Withheld for none.
[[nodiscard]] SiteAnswer answerOf(std::optional<ConsentScope> scope) noexcept;

/// Name of the answer in JSON.
[[nodiscard]] std::string_view siteAnswerName(SiteAnswer answer) noexcept;

}  // namespace boot
