// uses-cert: stamp-file GOLD CE8B-CF35-D222-BD92
/// @file
/// One read of the site, published in the cell.

#include "composition/site_read_job.hpp"

namespace composition {

/// Only Approved, Released and NotListed are answers of the site about the
/// image: an unreachable site keeps one of them.
// uses-cert: stamp GOLD AF65-C83A-DE63-54C3
api::SiteApprovalOutcome mergedOutcome(api::SiteApprovalOutcome held,
                                       api::SiteApprovalOutcome found) noexcept
{
    const bool answered = held == api::SiteApprovalOutcome::Approved ||
                          held == api::SiteApprovalOutcome::Released ||
                          held == api::SiteApprovalOutcome::NotListed;
    return found == api::SiteApprovalOutcome::SiteUnreachable && answered
               ? held
               : found;
}

// uses-cert: stamp GOLD 179A-3C34-E3ED-211F
SiteReadJob::SiteReadJob(const api::SiteApproval& site,
                         const boot::IRunningImage& image) noexcept
    : site_(site), image_(image)
{
}

/// Only this run writes the cell. The approved digest is written before the
/// first yes and never again, so a reader never sees it change.
// uses-cert: stamp GOLD 1618-0BCF-4BA5-A5D3
void SiteReadJob::run()
{
    if (!digest_) {
        const auto read = image_.appendedDigest();
        if (!read) {
            return;
        }
        digest_ = *read;
    }
    if (site_.approvalOf(*digest_) != boot::ApprovalVerdict::Withheld &&
        !approved_) {
        approved_ = *digest_;
    }
    cell_.store(mergedOutcome(cell_.load(std::memory_order_relaxed),
                              site_.outcome()),
                std::memory_order_release);
}

/// The outcome is read first: its acquire pairs with the release of run(),
/// so the digest it published is only read once it is settled.
// uses-cert: stamp GOLD D75B-F6CF-4F99-BBB4
boot::ApprovalVerdict SiteReadJob::approvalOf(
    const core::Sha256Digest& image) const
{
    const boot::ApprovalVerdict verdict = api::verdictOf(outcome());
    if (verdict == boot::ApprovalVerdict::Withheld || approved_ != image) {
        return boot::ApprovalVerdict::Withheld;
    }
    return verdict;
}

// uses-cert: stamp GOLD 0642-BA7A-E428-1A4D
api::SiteApprovalOutcome SiteReadJob::outcome() const noexcept
{
    return cell_.load(std::memory_order_acquire);
}

}  // namespace composition
