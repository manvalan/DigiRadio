// uses-cert: stamp-file GOLD 8033-BD31-D2C6-6789
/// @file
/// The read of the release site, as a job of the long worker.
#pragma once

#include <atomic>
#include <optional>

#include "api/site_approval.hpp"
#include "api/site_approval_status.hpp"
#include "boot/image_approval.hpp"
#include "boot/running_image.hpp"
#include "net_shell/background_job.hpp"

namespace composition {

/// Whether an outcome ends the reads of this boot: the site answered and
/// there is nothing to ask again.
[[nodiscard]] bool settles(api::SiteApprovalOutcome found) noexcept;

/// What the cell holds after a read that found this, over what it held. A
/// site that could not be reached says nothing about the manifest, so the
/// last answer of the site is kept.
[[nodiscard]] api::SiteApprovalOutcome mergedOutcome(
    api::SiteApprovalOutcome held, api::SiteApprovalOutcome found) noexcept;

/// Reads the manifest once per run and keeps what it found in an atomic
/// cell. The confirm task and the HTTP server read the cell, and never wait
/// for the network. Once the outcome settles, a run does nothing.
// uses-cert: stamp GOLD 997B-F6B1-3552-C6C3
class SiteReadJob final : public net_shell::IBackgroundJob,
                          public boot::IImageApproval,
                          public api::ISiteApprovalStatus {
public:
    /// Asks through the approval, about the running image; both must outlive
    /// the job.
    SiteReadJob(const api::SiteApproval& site,
                const boot::IRunningImage& image) noexcept;

    /// One read. It blocks on the network. The digest is hashed by the first
    /// run that can read it and kept, since the image does not change during
    /// a boot. A digest that cannot be read leaves the cell as it was, so
    /// that the schedule asks again.
    void run() override;

    /// Approved only if the cell says so for this digest; never blocks.
    [[nodiscard]] boot::ApprovalVerdict approvalOf(
        const core::Sha256Digest& image) const override;

    /// What the last read found; NotChecked before the first one.
    [[nodiscard]] api::SiteApprovalOutcome outcome() const noexcept override;

private:
    const api::SiteApproval& site_;
    const boot::IRunningImage& image_;
    /// The digest of the running image, once read; only run() touches it.
    std::optional<core::Sha256Digest> digest_;
    /// Written once, before Approved is published in the cell.
    std::optional<core::Sha256Digest> approved_;
    std::atomic<api::SiteApprovalOutcome> cell_ =
        api::SiteApprovalOutcome::NotChecked;
};

}  // namespace composition
