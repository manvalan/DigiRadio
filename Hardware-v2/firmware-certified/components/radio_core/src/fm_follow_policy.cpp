// uses-cert: stamp-file GOLD 0892-07F2-DCC1-90C2
/// @file
/// The FM follow policy.

#include "radio/fm_follow_policy.hpp"

namespace radio {

// uses-cert: stamp GOLD 01E0-5CA2-D86A-1407
std::optional<FmProbe> chooseAf(const FmProbe& current,
                                const FmProbe& candidate,
                                const FmFollowLimits& limits) noexcept
{
    const bool same = candidate.pi && candidate.pi == current.pi;
    const int gain = candidate.rssi.dbuv - current.rssi.dbuv;
    const bool better = candidate.rssi.dbuv > limits.minimum.dbuv &&
                        gain >= limits.gain.value();
    if (candidate.validity != SignalValidity::Valid || !same || !better) {
        return std::nullopt;
    }
    return candidate;
}

// uses-cert: stamp GOLD 2326-369B-65B8-5CC1
FmFollowPolicy::FmFollowPolicy(const FmFollowLimits& limits) noexcept
    : limits_(limits), gate_({limits.settle, limits.cooldown})
{
}

// uses-cert: stamp GOLD 68AA-FEA3-AAB3-B88F
void FmFollowPolicy::observe(SignalStrength rssi) noexcept
{
    gate_.observe(rssi.dbuv < limits_.weak.dbuv ? SignalCondition::Weak
                                                : SignalCondition::Fine);
}

// uses-cert: stamp GOLD 4DDA-E4F8-52D4-61C6
HuntNeed FmFollowPolicy::need(core::Instant<core::ms> now) const noexcept
{
    return gate_.need(now);
}

// uses-cert: stamp GOLD C5EF-07D4-480B-7CA6
void FmFollowPolicy::stationChanged(core::Instant<core::ms> now) noexcept
{
    gate_.stationChanged(now);
}

// uses-cert: stamp GOLD 1FDF-4EF7-3E35-747D
void FmFollowPolicy::hunted(core::Instant<core::ms> now) noexcept
{
    gate_.hunted(now);
}

}  // namespace radio
