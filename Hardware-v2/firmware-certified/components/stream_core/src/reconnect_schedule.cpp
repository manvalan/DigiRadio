// uses-cert: stamp-file GOLD 7AEC-5304-7325-CD51
/// @file
/// A step into the backoff for each failure; steady sound goes back to the
/// first one.

#include "stream/reconnect_schedule.hpp"

#include <algorithm>

#include "stream/stream_constants.hpp"

namespace stream {

// uses-cert: stamp GOLD AE75-1989-D4B9-CA99
bool isFirm(StreamError error) noexcept
{
    return error == StreamError::PlaylistLoop ||
           error == StreamError::OutOfMemory;
}

// uses-cert: stamp GOLD A21C-1824-DAB8-A116
void ReconnectSchedule::sounding(core::Instant<core::ms> now) noexcept
{
    if (!soundSince_) {
        soundSince_ = now;
    }
}

// uses-cert: stamp GOLD 18DA-DF08-BEB2-5F38
void ReconnectSchedule::silent(core::Instant<core::ms> now) noexcept
{
    if (soundSince_ && now - *soundSince_ >= kSteadySound) {
        step_ = 0;
    }
    soundSince_.reset();
}

// uses-cert: stamp GOLD C9F7-C74D-9CEB-379B
void ReconnectSchedule::fail(StreamError reason,
                             core::Instant<core::ms> now) noexcept
{
    silent(now);
    stopped_ = stopped_ || isFirm(reason);
    if (stopped_) {
        retryAt_.reset();
    } else if (reason == StreamError::UnsupportedFormat) {
        retryAt_ = now + kUnsupportedPause;
    } else {
        retryAt_ = now + kReconnectBackoff[step_];
        step_ = std::min(step_ + 1, kReconnectBackoff.size() - 1);
    }
}

// uses-cert: stamp GOLD 0B73-3054-D70D-B80B
void ReconnectSchedule::attempted() noexcept { retryAt_.reset(); }

// uses-cert: stamp GOLD 14AD-0AAE-1B80-15EA
void ReconnectSchedule::forget() noexcept { *this = ReconnectSchedule(); }

// uses-cert: stamp GOLD 2A0C-CCDC-28A4-822F
RetryVerdict ReconnectSchedule::verdict(
    core::Instant<core::ms> now) const noexcept
{
    return retryAt_ && now >= *retryAt_ ? RetryVerdict::Retry
                                        : RetryVerdict::Wait;
}

}  // namespace stream
