// uses-cert: stamp-file GOLD CEF8-AA63-66AD-7AFE
/// @file
/// A slow walk towards the trim proportional to the level error.

#include "stream/drift_trim.hpp"

#include <algorithm>

#include "stream/stream_constants.hpp"

namespace stream {

namespace {

/// The trim the level asks for: the whole limit when the level is off the
/// target by as much as the target itself.
// uses-cert: stamp GOLD 77D7-E96D-A42E-554A
std::int32_t wantedPpm(const RingBytes& fill) noexcept
{
    const std::int64_t target =
        fill.capacity().value() * kDriftTargetPercent / kWholePercent;
    if (target == 0) {
        return 0;
    }
    const std::int64_t ppm =
        (target - fill.level().value()) * kMaxDriftPpm / target;
    return static_cast<std::int32_t>(std::clamp<std::int64_t>(
        ppm, -kMaxDriftPpm, kMaxDriftPpm));
}

}  // namespace

// uses-cert: stamp GOLD 5496-B6E9-DE86-067F
void DriftTrim::observe(const RingBytes& fill,
                        core::Instant<core::ms> now) noexcept
{
    if (moved_ && now - *moved_ < kDriftPeriod) {
        return;
    }
    moved_ = now;
    ppm_ += std::clamp(wantedPpm(fill) - ppm_, -kDriftStepPpm, kDriftStepPpm);
}

// uses-cert: stamp GOLD 33B4-2D50-9335-8858
DriftPpm DriftTrim::trim() const noexcept
{
    return DriftPpm::clamped(core::Deviation<core::ppm>(ppm_));
}

}  // namespace stream
