// uses-cert: stamp-file GOLD 7DE2-7EE0-5A9C-A8B0
/// @file
/// The waits between the reads.

#include "composition/site_read_schedule.hpp"

#include "composition/site_read_constants.hpp"

namespace composition {

// uses-cert: stamp GOLD BC33-807D-0361-29DA
SiteReadTurn SiteReadSchedule::turnAt(
    core::Instant<core::ms> now) const noexcept
{
    if (!last_) {
        return SiteReadTurn::Submit;
    }
    return now - *last_ >= kSiteReadRetryWaits[waits_] ? SiteReadTurn::Submit
                                                       : SiteReadTurn::Wait;
}

/// The wait after the first read is the first of the list.
// uses-cert: stamp GOLD 3E7B-3B29-9134-A5C0
void SiteReadSchedule::submitted(core::Instant<core::ms> now) noexcept
{
    if (last_ && waits_ + 1 < kSiteReadRetryWaits.size()) {
        ++waits_;
    }
    last_ = now;
}

}  // namespace composition
