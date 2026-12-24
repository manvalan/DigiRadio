// uses-cert: stamp-file GOLD F2F5-3EA5-6C82-EA8D
/// @file
/// The return to DAB.

#include "radio/dab_return.hpp"

namespace radio {

// uses-cert: stamp GOLD DEE9-8590-45B9-82C1
DabReturnInterval::DabReturnInterval(std::uint16_t minutes) noexcept
    : minutes_(minutes)
{
}

// uses-cert: stamp GOLD CEF2-5093-BDAD-BEEC
RadioResult<DabReturnInterval> DabReturnInterval::make(
    std::uint32_t minutes) noexcept
{
    if (minutes > kDabReturnMaxMinutes) {
        return std::unexpected(RadioError::BadArgument);
    }
    return DabReturnInterval(static_cast<std::uint16_t>(minutes));
}

// uses-cert: stamp GOLD 4663-AC57-A8AA-7BE4
std::uint16_t DabReturnInterval::minutes() const noexcept
{
    return minutes_;
}

// uses-cert: stamp GOLD EE2C-8DE2-7534-59FE
core::Delay<core::ms> DabReturnInterval::period() const noexcept
{
    return kMinute * minutes_;
}

// uses-cert: stamp GOLD 66F2-80F8-4F23-FE32
void DabReturnPolicy::arm(const DabReturnTarget& target,
                          core::Instant<core::ms> now) noexcept
{
    target_ = target;
    lastTry_ = now;
}

// uses-cert: stamp GOLD C23C-66B5-F0E6-9795
void DabReturnPolicy::cancel() noexcept
{
    target_.reset();
}

// uses-cert: stamp GOLD 9AD3-3EBA-1D4C-E508
std::optional<DabReturnTarget> DabReturnPolicy::target() const noexcept
{
    return target_;
}

// uses-cert: stamp GOLD 2A6F-7F59-2284-F375
std::optional<DabReturnTarget> DabReturnPolicy::due(
    core::Instant<core::ms> now, DabReturnInterval interval) const noexcept
{
    const bool waited = now - lastTry_ >= interval.period();
    if (interval.minutes() == 0 || !waited) {
        return std::nullopt;
    }
    return target_;
}

// uses-cert: stamp GOLD 036B-BC63-7BF0-3D33
void DabReturnPolicy::tried(core::Instant<core::ms> now) noexcept
{
    lastTry_ = now;
}

}  // namespace radio
