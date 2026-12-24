// uses-cert: stamp-file GOLD 686E-791E-BAE0-4140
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
// uses-cert: stamp GOLD AB3E-BCFC-90C5-8BEC
core::Delay<core::s> elapsed(const TimeSample& sample,
                             core::Instant<core::ms> at)
{
    return core::fromChrono<core::s>(std::chrono::floor<std::chrono::seconds>(
        core::toChrono(at - sample.takenAt)));
}

}  // namespace

// uses-cert: stamp GOLD A427-BA6F-740A-67FE
std::expected<void, SyncRefusal> Clock::offer(const TimeSample& sample)
{
    const std::scoped_lock lock(mutex_);
    const auto verdict = SyncPolicy::verdict(sample_, sample);
    if (verdict) {
        sample_ = sample;
    }
    return verdict;
}

// uses-cert: stamp GOLD D899-F49A-9BD2-51F0
std::expected<LocalTime, ClockError> Clock::now(
    core::Instant<core::ms> at) const
{
    return utc(at).transform(&RomeTime::fromUtc);
}

// uses-cert: stamp GOLD CDE8-6954-D968-7CF7
std::expected<UtcTime, ClockError> Clock::utc(
    core::Instant<core::ms> at) const
{
    const std::optional<TimeSample> sample = current();
    if (!sample) {
        return std::unexpected(ClockError::NotSynced);
    }
    return sample->utc + elapsed(*sample, at);
}

// uses-cert: stamp GOLD 0600-C236-593E-DBD0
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

// uses-cert: stamp GOLD 86C0-F4CA-50E9-011F
std::optional<TimeSample> Clock::current() const
{
    const std::scoped_lock lock(mutex_);
    return sample_;
}

}  // namespace svc
