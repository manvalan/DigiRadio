// uses-cert: stamp-file GOLD 3946-6360-7608-994B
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

/// What the cell holds after a read that found this, over what it held. A
/// site that could not be reached says nothing about the manifest, so the
/// last answer of the site is kept.
[[nodiscard]] api::SiteApprovalOutcome mergedOutcome(
    api::SiteApprovalOutcome held, api::SiteApprovalOutcome found) noexcept;

/// Reads the manifest once per run and keeps what it found in an atomic
/// cell. The confirm task and the HTTP server read the cell, and never wait
/// for the network. Every run reads again: a manifest uploaded late gives
/// the yes, a withdrawn one takes it back.
// uses-cert: stamp GOLD 1BFE-C1F9-5FE2-6B52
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
    /// Written once, before the first yes is published in the cell, and
    /// never again: readers look at it only after a yes.
    std::optional<core::Sha256Digest> approved_;
    std::atomic<api::SiteApprovalOutcome> cell_ =
        api::SiteApprovalOutcome::NotChecked;
};

}  // namespace composition
