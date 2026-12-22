// uses-cert: stamp-file GOLD D504-6B36-B47B-8317
/// @file
/// The A2DP state as an order follows it.

#include "bt1058/bt_a2dp_probe.hpp"

#include "bt1058/bt_speaker_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD D0A4-EE4A-C83A-1A0D
void BtA2dpProbe::restart(core::Instant<core::ms> now) noexcept
{
    tracker_.forgetModule();
    asked_.reset();
    tried_ = false;
    since_ = now;
}

// uses-cert: stamp GOLD 8816-F64C-78C4-4421
void BtA2dpProbe::enterStep(core::Instant<core::ms> now) noexcept
{
    since_ = now;
}

// uses-cert: stamp GOLD 7206-E786-5B11-2186
void BtA2dpProbe::onEvent(const BtEvent& event) noexcept
{
    tracker_.onEvent(event);
    tried_ = tried_ || tracker_.state() == A2dpState::Connecting;
}

// uses-cert: stamp GOLD DCD1-8291-4776-20AA
void BtA2dpProbe::markAsked(core::Instant<core::ms> now) noexcept
{
    asked_ = now;
}

// uses-cert: stamp GOLD 7B4C-FB10-10AD-28D2
std::optional<BtJobLine> BtA2dpProbe::askLine(
    core::Instant<core::ms> now) const noexcept
{
    if (asked_ && now - *asked_ < core::Delay<core::ms>{kBtProbePeriodMs}) {
        return std::nullopt;
    }
    return BtJobLine{kAtAskA2dp};
}

// uses-cert: stamp GOLD B624-0668-B5F2-1B8B
bool BtA2dpProbe::hasPassed(core::Instant<core::ms> now,
                            core::Delay<core::ms> wait) const noexcept
{
    return now - since_ >= wait;
}

// uses-cert: stamp GOLD DA3A-32C6-DF61-6A44
A2dpState BtA2dpProbe::state() const noexcept { return tracker_.state(); }

// uses-cert: stamp GOLD A711-3D35-07C7-1485
bool BtA2dpProbe::isFree(core::Instant<core::ms> now) const noexcept
{
    return state() == A2dpState::Standby ||
           hasPassed(now, core::Delay<core::ms>{kBtIdleWaitMs});
}

// uses-cert: stamp GOLD 2088-ADC1-032E-707A
bool BtA2dpProbe::isSettled(core::Instant<core::ms> now) const noexcept
{
    return state() == A2dpState::Paused ||
           hasPassed(now, core::Delay<core::ms>{kBtStreamWaitMs});
}

// uses-cert: stamp GOLD 9C24-AF63-3EE1-F0C6
bool BtA2dpProbe::isLinked() const noexcept
{
    return tracker_.canStartAudio() || state() == A2dpState::Streaming;
}

// uses-cert: stamp GOLD 2CA2-53E7-C710-CE82
bool BtA2dpProbe::hasGivenUp() const noexcept
{
    return tried_ && state() == A2dpState::Standby;
}

}  // namespace bt1058
