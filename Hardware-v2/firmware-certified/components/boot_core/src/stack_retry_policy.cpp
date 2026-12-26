// uses-cert: stamp-file GOLD 75BB-4A8F-1755-15CE
/// @file
/// Verdict and delay of the retries of the network start.

#include "boot/stack_retry_policy.hpp"

#include <algorithm>

#include "boot/stack_retry_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 9523-DF47-841F-5324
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

// uses-cert: stamp GOLD 7EFD-58A2-5A32-5C5A
void StackRetryPolicy::stayWithoutSafe() noexcept
{
    if (verdict_ == StackVerdict::GoToSafe) {
        verdict_ = StackVerdict::RetryLater;
    }
}

// uses-cert: stamp GOLD 7861-3CB0-0DA0-9F43
void StackRetryPolicy::schedule(core::Instant<core::ms> now) noexcept
{
    if (!next_) {
        next_ = now + delay_;
    }
}

// uses-cert: stamp GOLD DA33-4848-D2A8-99BE
void StackRetryPolicy::onSuccess() noexcept
{
    delay_ = core::Delay<core::ms>{0};
    next_.reset();
    verdict_ = StackVerdict::Started;
}

// uses-cert: stamp GOLD 26D8-473D-0056-842F
bool StackRetryPolicy::due(core::Instant<core::ms> now) const noexcept
{
    return next_.has_value() && now >= *next_;
}

// uses-cert: stamp GOLD 801B-F004-FF1F-BC59
StackVerdict StackRetryPolicy::verdict() const noexcept
{
    return verdict_;
}

// uses-cert: stamp GOLD 762E-9F79-E832-25D8
StackAttempts StackRetryPolicy::attempts() const noexcept
{
    return attempts_;
}

}  // namespace boot
