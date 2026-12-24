// uses-cert: stamp-file GOLD 16B6-B86B-FA7A-C36C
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

// uses-cert: stamp GOLD 703C-0434-C618-1D9D
boot::ApprovalVerdict SiteReadJob::approvalOf(
    const core::Sha256Digest& image) const
{
    if (approved_ != image) {
        return boot::ApprovalVerdict::Withheld;
    }
    return api::verdictOf(outcome());
}

// uses-cert: stamp GOLD 88DF-6B87-3D94-B045
api::SiteApprovalOutcome SiteReadJob::outcome() const noexcept
{
    return cell_.load(std::memory_order_acquire);
}

}  // namespace composition
