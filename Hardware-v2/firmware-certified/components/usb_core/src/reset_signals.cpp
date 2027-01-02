// uses-cert: stamp-file GOLD A435-18D4-389E-4BFF
/// @file
/// The steps of ClassicReset, in order and in time.
#include "usb/reset_signals.hpp"

#include "usb/usb_constants.hpp"

namespace usb {

// uses-cert: stamp GOLD 9E09-93F5-3F32-1419
void ResetSignals::observe(LineState lines,
                           core::Instant<core::ms> at) noexcept
{
    completed_ = false;
    if (last_ != lines) {
        last_ = lines;
        step(lines, at);
    }
}

// uses-cert: stamp GOLD 5E63-5F93-3294-720A
bool ResetSignals::completed() const noexcept
{
    return completed_;
}

// uses-cert: stamp GOLD 95B9-7A83-F238-0043
void ResetSignals::step(LineState lines, core::Instant<core::ms> at) noexcept
{
    if (lines == kClassicResetSteps.front()) {
        started_ = at;
        matched_ = 1;
        return;
    }
    matched_ = continues(lines, at) ? matched_ + 1 : 0;
    completed_ = matched_ == kClassicResetSteps.size();
    if (completed_) {
        matched_ = 0;
    }
}

// uses-cert: stamp GOLD D2CA-6FC9-86EA-9157
bool ResetSignals::continues(LineState lines,
                             core::Instant<core::ms> at) const noexcept
{
    // With nothing matched the next step is the first one, which step()
    // takes before it asks.
    return lines == kClassicResetSteps[matched_] &&
           at - started_ <= kResetSequenceLimit;
}

}  // namespace usb
