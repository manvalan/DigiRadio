// uses-cert: stamp-file GOLD 064A-143D-1182-1B87
/// @file
/// The DAB follow policy.

#include "radio/dab_follow_policy.hpp"

namespace radio {

// uses-cert: stamp GOLD 5CFD-073F-CA92-13F9
bool isReceived(const DabSignal& signal,
                core::Ratio<core::percent> least) noexcept
{
    return signal.lock.acquisition == Acquisition::Acquired &&
           signal.fic.quality >= least;
}

// uses-cert: stamp GOLD F535-ACE1-E7EA-B138
void DabFollowPolicy::track(std::optional<DabServiceId> service,
                            core::Instant<core::ms> now) noexcept
{
    if (service != service_) {
        service_ = service;
        readAt_.reset();
        gate_.stationChanged(now);
    }
}

// uses-cert: stamp GOLD F3DC-7A71-C6D1-5CC2
void DabFollowPolicy::observe(const DabSignal& signal) noexcept
{
    gate_.observe(isReceived(signal, kDabWeakFic) ? SignalCondition::Fine
                                                  : SignalCondition::Weak);
}

// uses-cert: stamp GOLD 5E8E-379F-B04A-D0CC
HuntNeed DabFollowPolicy::need(core::Instant<core::ms> now) const noexcept
{
    return gate_.need(now);
}

// uses-cert: stamp GOLD 94B0-CD9A-D19A-7020
void DabFollowPolicy::hunted(core::Instant<core::ms> now) noexcept
{
    gate_.hunted(now);
}

// uses-cert: stamp GOLD E2BE-1D70-1BBC-7485
bool DabFollowPolicy::wantsLinks(core::Instant<core::ms> now) const noexcept
{
    return !readAt_ || now - *readAt_ >= kDabLinkageMaxAge;
}

// uses-cert: stamp GOLD B9B6-F3CD-39DF-0053
void DabFollowPolicy::linksRead(core::Instant<core::ms> now) noexcept
{
    readAt_ = now;
}

}  // namespace radio
