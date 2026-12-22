// uses-cert: stamp-file GOLD 1BB7-9598-4397-6F5E
/// @file
/// The FM follow policy.

#include "radio/fm_follow_policy.hpp"

namespace radio {

// uses-cert: stamp GOLD 20FA-1CAB-293D-A8B7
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

// uses-cert: stamp GOLD CB30-31CB-1374-9027
FmFollowPolicy::FmFollowPolicy(const FmFollowLimits& limits) noexcept
    : limits_(limits), gate_({limits.settle, limits.cooldown})
{
}

// uses-cert: stamp GOLD 7DD1-A7E0-C78D-FF8E
void FmFollowPolicy::observe(SignalStrength rssi) noexcept
{
    gate_.observe(rssi.dbuv < limits_.weak.dbuv ? SignalCondition::Weak
                                                : SignalCondition::Fine);
}

// uses-cert: stamp GOLD 7972-B686-091D-9E57
HuntNeed FmFollowPolicy::need(core::Instant<core::ms> now) const noexcept
{
    return gate_.need(now);
}

// uses-cert: stamp GOLD 502D-5057-4A6A-284C
void FmFollowPolicy::stationChanged(core::Instant<core::ms> now) noexcept
{
    gate_.stationChanged(now);
}

// uses-cert: stamp GOLD 22A5-0747-DC8F-FC9F
void FmFollowPolicy::hunted(core::Instant<core::ms> now) noexcept
{
    gate_.hunted(now);
}

}  // namespace radio
