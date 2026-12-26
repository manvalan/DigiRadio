// uses-cert: stamp-file GOLD 8384-9D73-235B-B2BE
/// @file
/// Verdict and delay of the retries of the network start.

#include "boot/stack_retry_policy.hpp"

#include <algorithm>

#include "boot/stack_retry_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 73F8-44D2-EEA2-97AF
void StackRetryPolicy::onFailure(ImageTrust trust) noexcept
{
    attempts_ = attempts_.next();
    delay_ = delay_ == core::Delay<core::ms>{0}
                 ? kStackRetryFirst
                 : std::min(delay_ * 2, kStackRetryLongest);
    next_.reset();
    verdict_ = trust == ImageTrust::Confirmed ? StackVerdict::RetryLater
                                              : StackVerdict::GoToSafe;
}

// uses-cert: stamp GOLD 677C-F7F8-96B0-CAA8
void StackRetryPolicy::schedule(core::Instant<core::ms> now) noexcept
{
    if (!next_) {
        next_ = now + delay_;
    }
}

// uses-cert: stamp GOLD 9382-108B-2249-F759
void StackRetryPolicy::onSuccess() noexcept
{
    delay_ = core::Delay<core::ms>{0};
    next_.reset();
    verdict_ = StackVerdict::Started;
}

// uses-cert: stamp GOLD 4E4F-587A-CCFB-A2CA
bool StackRetryPolicy::due(core::Instant<core::ms> now) const noexcept
{
    return next_.has_value() && now >= *next_;
}

// uses-cert: stamp GOLD 9242-51EA-3C2E-DB80
StackVerdict StackRetryPolicy::verdict() const noexcept
{
    return verdict_;
}

// uses-cert: stamp GOLD 5B5C-624E-DBFE-8827
StackAttempts StackRetryPolicy::attempts() const noexcept
{
    return attempts_;
}

}  // namespace boot
