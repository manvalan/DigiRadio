// uses-cert: stamp-file GOLD 05D4-8B06-693D-375B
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

// uses-cert: stamp GOLD B535-F6D4-A292-212B
SiteReadJob::SiteReadJob(const api::SiteApproval& site,
                         const boot::IRunningImage& image) noexcept
    : site_(site), image_(image)
{
}

/// Only this run writes the cell, and it stops for good once settled: the
/// digest is never rewritten after a reader may look at it.
// uses-cert: stamp GOLD 73DC-C6D6-D333-8D95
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
    cell_.store(mergedOutcome(cell_.load(std::memory_order_relaxed),
                              site_.outcome()),
                std::memory_order_release);
}

/// The outcome is read first: its acquire pairs with the release of run(),
/// so the digest it published is only read once it is settled.
// uses-cert: stamp GOLD 2F2B-DF45-5F66-15CB
boot::ApprovalVerdict SiteReadJob::approvalOf(
    const core::Sha256Digest& image) const
{
    const boot::ApprovalVerdict verdict = api::verdictOf(outcome());
    if (verdict == boot::ApprovalVerdict::Withheld || approved_ != image) {
        return boot::ApprovalVerdict::Withheld;
    }
    return verdict;
}

// uses-cert: stamp GOLD 3E21-A1DC-036B-6976
api::SiteApprovalOutcome SiteReadJob::outcome() const noexcept
{
    return cell_.load(std::memory_order_acquire);
}

}  // namespace composition
