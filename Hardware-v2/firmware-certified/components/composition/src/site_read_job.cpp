// uses-cert: stamp-file GOLD C54F-E638-3B34-7E4F
/// @file
/// One read of the site, published in the cell.

#include "composition/site_read_job.hpp"

namespace composition {

// uses-cert: stamp GOLD 53A7-281B-7427-BAD4
bool settles(api::SiteApprovalOutcome found) noexcept
{
    return found != api::SiteApprovalOutcome::NotChecked &&
           found != api::SiteApprovalOutcome::SiteUnreachable;
}

// uses-cert: stamp GOLD B535-F6D4-A292-212B
SiteReadJob::SiteReadJob(const api::SiteApproval& site,
                         const boot::IRunningImage& image) noexcept
    : site_(site), image_(image)
{
}

/// Only this run writes the cell, and it stops for good once Approved: the
/// digest is never rewritten after a reader may look at it.
// uses-cert: stamp GOLD 7FC0-E4FC-B81E-FA00
void SiteReadJob::run()
{
    if (settles(cell_.load(std::memory_order_relaxed))) {
        return;
    }
    if (!digest_) {
        const auto read = image_.appendedDigest();
        if (!read) {
            return;
        }
        digest_ = *read;
    }
    if (site_.approvalOf(*digest_) == boot::ApprovalVerdict::Approved) {
        approved_ = *digest_;
    }
    cell_.store(site_.outcome(), std::memory_order_release);
}

// uses-cert: stamp GOLD 3C5D-CAC1-9B76-9D28
boot::ApprovalVerdict SiteReadJob::approvalOf(
    const core::Sha256Digest& image) const
{
    return outcome() == api::SiteApprovalOutcome::Approved &&
                   approved_ == image
               ? boot::ApprovalVerdict::Approved
               : boot::ApprovalVerdict::Withheld;
}

// uses-cert: stamp GOLD 3E21-A1DC-036B-6976
api::SiteApprovalOutcome SiteReadJob::outcome() const noexcept
{
    return cell_.load(std::memory_order_acquire);
}

}  // namespace composition
