// uses-cert: stamp-file GOLD 0C6C-9F7C-3258-A852
/// @file
/// The time of the device from one sample and the monotonic clock.

#include "svc/clock.hpp"

#include <algorithm>
#include <chrono>

#include "svc/clock_constants.hpp"
#include "svc/rome_time.hpp"
#include "svc/sync_policy.hpp"

namespace svc {
namespace {

/// Whole seconds from the sample to the instant, rounded down.
// uses-cert: stamp GOLD 900E-CB30-DB80-75F5
core::Delay<core::s> elapsed(const TimeSample& sample,
                             core::Instant<core::ms> at)
{
    return core::fromChrono<core::s>(std::chrono::floor<std::chrono::seconds>(
        core::toChrono(at - sample.takenAt)));
}

}  // namespace

// uses-cert: stamp GOLD D357-C216-E2D6-42E8
std::expected<void, SyncRefusal> Clock::offer(const TimeSample& sample)
{
    const std::scoped_lock lock(mutex_);
    const auto verdict = SyncPolicy::verdict(sample_, sample);
    if (verdict) {
        sample_ = sample;
    }
    return verdict;
}

// uses-cert: stamp GOLD 0C27-9A53-5448-CA1A
std::expected<LocalTime, ClockError> Clock::now(
    core::Instant<core::ms> at) const
{
    return utc(at).transform(&RomeTime::fromUtc);
}

// uses-cert: stamp GOLD 18E4-7682-9294-D2B9
std::expected<UtcTime, ClockError> Clock::utc(
    core::Instant<core::ms> at) const
{
    const std::optional<TimeSample> sample = current();
    if (!sample) {
        return std::unexpected(ClockError::NotSynced);
    }
    return sample->utc + elapsed(*sample, at);
}

// uses-cert: stamp GOLD 51B6-7C08-8066-F191
ClockStatus Clock::status(core::Instant<core::ms> at) const
{
    const std::optional<TimeSample> sample = current();
    if (!sample) {
        return {ClockState::NotSynced, {}, {}};
    }
    const auto age = std::max(elapsed(*sample, at), core::Delay<core::s>{0});
    const auto state =
        age < kSourceExpiry ? ClockState::Synced : ClockState::Holdover;
    return {state, sample->source, age};
}

// uses-cert: stamp GOLD EFFC-A2FE-13BC-B08D
std::optional<TimeSample> Clock::current() const
{
    const std::scoped_lock lock(mutex_);
    return sample_;
}

}  // namespace svc
