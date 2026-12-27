// uses-cert: stamp-file GOLD 46ED-D5E2-E74C-9D3E
/// @file
/// The time the web radio has starts with the first call of a session.

#include "stream/stream_priority.hpp"

#include "stream/stream_constants.hpp"

namespace stream {

// uses-cert: stamp GOLD 7589-2BEF-DB8C-622D
void StreamPriority::phoneStarted(core::Instant<core::ms> now) noexcept
{
    if (!phoneSince_) {
        phoneSince_ = now;
    }
}

// uses-cert: stamp GOLD 547D-85E9-DAC3-FE0E
void StreamPriority::webRadioYielded() noexcept
{
    yielded_ = phoneSince_.has_value();
}

// uses-cert: stamp GOLD 5AB1-D02E-5673-9432
void StreamPriority::phoneEnded() noexcept
{
    phoneSince_.reset();
    yielded_ = false;
}

// uses-cert: stamp GOLD 355B-E72F-F51E-A1DE
PriorityVerdict StreamPriority::verdict(
    core::Instant<core::ms> now) const noexcept
{
    if (!phoneSince_) {
        return PriorityVerdict::WebRadioFree;
    }
    if (yielded_) {
        return PriorityVerdict::WebRadioYielded;
    }
    return now - *phoneSince_ < kYieldLimit
               ? PriorityVerdict::WebRadioMustYield
               : PriorityVerdict::WebRadioOverdue;
}

}  // namespace stream
