// uses-cert: stamp-file GOLD F105-B995-A0C0-860B
/// @file
/// The waits between the reads.

#include "composition/site_read_schedule.hpp"

#include "composition/site_read_constants.hpp"
#include "composition/site_read_job.hpp"

namespace composition {

// uses-cert: stamp GOLD 35F6-BA1E-6D87-F364
SiteReadTurn SiteReadSchedule::turnAt(
    core::Instant<core::ms> now,
    api::SiteApprovalOutcome found) const noexcept
{
    if (settles(found)) {
        return SiteReadTurn::Wait;
    }
    if (!last_) {
        return SiteReadTurn::Submit;
    }
    return now - *last_ >= kSiteReadRetryWaits[waits_] ? SiteReadTurn::Submit
                                                       : SiteReadTurn::Wait;
}

/// The wait after the first read is the first of the list.
// uses-cert: stamp GOLD A583-14BF-5EFB-7AE9
void SiteReadSchedule::submitted(core::Instant<core::ms> now) noexcept
{
    if (last_ && waits_ + 1 < kSiteReadRetryWaits.size()) {
        ++waits_;
    }
    last_ = now;
}

}  // namespace composition
