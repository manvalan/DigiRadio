// uses-cert: stamp-file GOLD 5674-387E-6AC8-CFC9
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

// uses-cert: stamp GOLD C8B0-3050-B4DB-78BE
SiteReadJob::SiteReadJob(const api::SiteApproval& site,
                         const boot::IRunningImage& image) noexcept
    : site_(site), image_(image)
{
}

/// Only this run writes the cell, and it stops for good once Approved: the
/// digest is never rewritten after a reader may look at it.
// uses-cert: stamp GOLD 6229-892E-FCB2-3211
void SiteReadJob::run()
{
    if (settles(cell_.load(std::memory_order_relaxed))) {
        return;
    }
    const auto digest = image_.appendedDigest();
    if (!digest) {
        return;
    }
    if (site_.approvalOf(*digest) == boot::ApprovalVerdict::Approved) {
        approved_ = *digest;
    }
    cell_.store(site_.outcome(), std::memory_order_release);
}

// uses-cert: stamp GOLD AECF-C9DC-6F22-6FDA
boot::ApprovalVerdict SiteReadJob::approvalOf(
    const core::Sha256Digest& image) const
{
    return outcome() == api::SiteApprovalOutcome::Approved &&
                   approved_ == image
               ? boot::ApprovalVerdict::Approved
               : boot::ApprovalVerdict::Withheld;
}

// uses-cert: stamp GOLD 2191-AC4F-76D3-757D
api::SiteApprovalOutcome SiteReadJob::outcome() const noexcept
{
    return cell_.load(std::memory_order_acquire);
}

}  // namespace composition
