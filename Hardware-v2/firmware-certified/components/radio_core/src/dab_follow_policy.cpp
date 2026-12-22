// uses-cert: stamp-file GOLD 1154-FAC9-76D8-2BBC
/// @file
/// The DAB follow policy.

#include "radio/dab_follow_policy.hpp"

namespace radio {

// uses-cert: stamp GOLD D64C-7C56-DC53-B9BF
bool isReceived(const DabSignal& signal,
                core::Ratio<core::percent> least) noexcept
{
    return signal.lock.acquisition == Acquisition::Acquired &&
           signal.fic.quality >= least;
}

// uses-cert: stamp GOLD F54C-50CF-1BA6-11C4
void DabFollowPolicy::track(std::optional<DabServiceId> service,
                            core::Instant<core::ms> now) noexcept
{
    if (service != service_) {
        service_ = service;
        readAt_.reset();
        gate_.stationChanged(now);
    }
}

// uses-cert: stamp GOLD 2051-6A52-A9C7-82E9
void DabFollowPolicy::observe(const DabSignal& signal) noexcept
{
    gate_.observe(isReceived(signal, kDabWeakFic) ? SignalCondition::Fine
                                                  : SignalCondition::Weak);
}

// uses-cert: stamp GOLD DD67-B7CA-2ADE-9CBE
HuntNeed DabFollowPolicy::need(core::Instant<core::ms> now) const noexcept
{
    return gate_.need(now);
}

// uses-cert: stamp GOLD EB6B-9180-829F-0F7A
void DabFollowPolicy::hunted(core::Instant<core::ms> now) noexcept
{
    gate_.hunted(now);
}

// uses-cert: stamp GOLD 8B1F-8A94-5859-A7C3
bool DabFollowPolicy::wantsLinks(core::Instant<core::ms> now) const noexcept
{
    return !readAt_ || now - *readAt_ >= kDabLinkageMaxAge;
}

// uses-cert: stamp GOLD 5182-9073-4CB1-51B7
void DabFollowPolicy::linksRead(core::Instant<core::ms> now) noexcept
{
    readAt_ = now;
}

}  // namespace radio
