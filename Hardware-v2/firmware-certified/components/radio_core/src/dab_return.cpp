// uses-cert: stamp-file GOLD 7D48-2E9A-3CA9-9A64
/// @file
/// The return to DAB.

#include "radio/dab_return.hpp"

namespace radio {

// uses-cert: stamp GOLD 0DE4-FB0C-4D0F-1ECD
DabReturnInterval::DabReturnInterval(std::uint16_t minutes) noexcept
    : minutes_(minutes)
{
}

// uses-cert: stamp GOLD BD13-AA21-F089-7420
RadioResult<DabReturnInterval> DabReturnInterval::make(
    std::uint32_t minutes) noexcept
{
    if (minutes > kDabReturnMaxMinutes) {
        return std::unexpected(RadioError::BadArgument);
    }
    return DabReturnInterval(static_cast<std::uint16_t>(minutes));
}

// uses-cert: stamp GOLD 4EA1-6134-B715-C322
std::uint16_t DabReturnInterval::minutes() const noexcept
{
    return minutes_;
}

// uses-cert: stamp GOLD CBEF-62D4-E23F-EF51
core::Delay<core::ms> DabReturnInterval::period() const noexcept
{
    return kMinute * minutes_;
}

// uses-cert: stamp GOLD 2541-F47B-C616-F9B7
void DabReturnPolicy::arm(const DabReturnTarget& target,
                          core::Instant<core::ms> now) noexcept
{
    target_ = target;
    lastTry_ = now;
}

// uses-cert: stamp GOLD 34B8-B849-A4AC-4B2A
void DabReturnPolicy::cancel() noexcept
{
    target_.reset();
}

// uses-cert: stamp GOLD BBFA-93DA-CA6D-9889
std::optional<DabReturnTarget> DabReturnPolicy::target() const noexcept
{
    return target_;
}

// uses-cert: stamp GOLD 80DE-A225-11ED-BFDE
std::optional<DabReturnTarget> DabReturnPolicy::due(
    core::Instant<core::ms> now, DabReturnInterval interval) const noexcept
{
    const bool waited = now - lastTry_ >= interval.period();
    if (interval.minutes() == 0 || !waited) {
        return std::nullopt;
    }
    return target_;
}

// uses-cert: stamp GOLD 8DDA-C9BB-1760-FC9E
void DabReturnPolicy::tried(core::Instant<core::ms> now) noexcept
{
    lastTry_ = now;
}

}  // namespace radio
