// uses-cert: stamp-file GOLD AF9E-BF11-870A-988E
/// @file
/// The approval of the running image, as the release manifest publishes it.
#pragma once

#include <atomic>
#include <cstddef>
#include <span>

#include "api/release_manifest.hpp"
#include "api/release_types.hpp"
#include "api/site_approval_status.hpp"
#include "api/site_fetch.hpp"
#include "boot/image_approval.hpp"
#include "core/ids.hpp"

namespace api {

/// The release a manifest must be of to approve anything here.
// uses-cert: stamp GOLD E515-E68D-163F-7E10
struct ExpectedRelease {
    /// Board of this firmware.
    BoardModel board;
    /// Project of this firmware.
    ProjectName project;
};

/// The verdict an outcome gives: Approved and Released as found, everything
/// else Withheld.
[[nodiscard]] boot::ApprovalVerdict verdictOf(
    SiteApprovalOutcome outcome) noexcept;

/// Reads the manifest at its fixed place and approves an image only when
/// "approved" lists its digest, the SHA-256 appended to the image; when
/// "released" lists it too, the verdict is Released. Everything else is
/// Withheld.
// uses-cert: stamp GOLD 75A2-4471-0787-0298
class SiteApproval final : public boot::IImageApproval,
                           public ISiteApprovalStatus {
public:
    /// Reads through the port, which must outlive it.
    SiteApproval(const ISiteFetch& site, ExpectedRelease expected);

    /// The verdict of the manifest. It blocks on the network, and keeps what
    /// it found for outcome().
    [[nodiscard]] boot::ApprovalVerdict approvalOf(
        const core::Sha256Digest& image) const override;

    /// What the last question found.
    [[nodiscard]] SiteApprovalOutcome outcome() const noexcept override;

private:
    [[nodiscard]] SiteApprovalOutcome ask(const ImageDigest& image) const;
    [[nodiscard]] SiteApprovalOutcome judge(std::span<const std::byte> body,
                                            const ImageDigest& image) const;

    const ISiteFetch& site_;
    SiteUrl manifest_;
    ExpectedRelease expected_;
    /// Written by the confirm task, read by the HTTP server task.
    mutable std::atomic<SiteApprovalOutcome> outcome_ =
        SiteApprovalOutcome::NotChecked;
};

}  // namespace api
