// uses-cert: stamp-file GOLD 9160-E4CE-8773-C867
/// @file
/// The waits between the reads.

#include "composition/site_read_schedule.hpp"

#include "composition/site_read_constants.hpp"
#include "composition/site_read_job.hpp"

namespace composition {

// uses-cert: stamp GOLD 3BFC-5B73-0ED7-4DBC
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
// uses-cert: stamp GOLD 6A20-23A8-C319-61E4
void SiteReadSchedule::submitted(core::Instant<core::ms> now) noexcept
{
    if (last_ && waits_ + 1 < kSiteReadRetryWaits.size()) {
        ++waits_;
    }
    last_ = now;
}

}  // namespace composition
