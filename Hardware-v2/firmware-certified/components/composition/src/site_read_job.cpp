// uses-cert: stamp-file GOLD 5162-DFF1-CE52-C235
/// @file
/// One read of the site, published in the cell.

#include "composition/site_read_job.hpp"

namespace composition {

// uses-cert: stamp GOLD CC6A-9446-4FF7-385D
bool settles(api::SiteApprovalOutcome found) noexcept
{
    return found != api::SiteApprovalOutcome::NotChecked &&
           found != api::SiteApprovalOutcome::SiteUnreachable;
}

// uses-cert: stamp GOLD 1105-4BAA-53C4-B7D7
SiteReadJob::SiteReadJob(const api::SiteApproval& site,
                         const boot::IRunningImage& image) noexcept
    : site_(site), image_(image)
{
}

/// Only this run writes the cell, and it stops for good once settled: the
/// digest is never rewritten after a reader may look at it.
// uses-cert: stamp GOLD C6F4-6956-D010-B6C0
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
    if (site_.approvalOf(*digest_) != boot::ApprovalVerdict::Withheld) {
        approved_ = *digest_;
    }
    cell_.store(site_.outcome(), std::memory_order_release);
}

/// The outcome is read first: its acquire pairs with the release of run(),
/// so the digest it published is only read once it is settled.
// uses-cert: stamp GOLD BA5D-EEA2-7A92-82C9
boot::ApprovalVerdict SiteReadJob::approvalOf(
    const core::Sha256Digest& image) const
{
    const boot::ApprovalVerdict verdict = api::verdictOf(outcome());
    if (verdict == boot::ApprovalVerdict::Withheld || approved_ != image) {
        return boot::ApprovalVerdict::Withheld;
    }
    return verdict;
}

// uses-cert: stamp GOLD 88DF-6B87-3D94-B045
api::SiteApprovalOutcome SiteReadJob::outcome() const noexcept
{
    return cell_.load(std::memory_order_acquire);
}

}  // namespace composition
