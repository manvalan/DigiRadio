// uses-cert: stamp-file GOLD 2D60-AE9B-3F94-1D3C
/// @file
/// The A2DP state as an order follows it.

#include "bt1058/bt_a2dp_probe.hpp"

#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_speaker_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 3CF9-C175-F56C-965F
void BtA2dpProbe::restart(core::Instant<core::ms> now) noexcept
{
    tracker_.forgetModule();
    asked_.reset();
    tried_ = false;
    settled_ = false;
    since_ = now;
}

// uses-cert: stamp GOLD 2FF1-016F-DAFE-1D14
void BtA2dpProbe::enterStep(core::Instant<core::ms> now) noexcept
{
    since_ = now;
}

// uses-cert: stamp GOLD D497-22A0-D075-4269
void BtA2dpProbe::onEvent(const BtEvent& event) noexcept
{
    tracker_.onEvent(event);
    if (event.kind == BtEventKind::A2dpStatus) {
        settled_ = event.number == kA2dpStatusSettled;
    }
    tried_ = tried_ || tracker_.state() == A2dpState::Connecting;
}

// uses-cert: stamp GOLD B898-AA61-3D1F-F2D0
void BtA2dpProbe::markAsked(core::Instant<core::ms> now) noexcept
{
    asked_ = now;
}

// uses-cert: stamp GOLD 1F81-5B23-1E66-144F
std::optional<BtJobLine> BtA2dpProbe::askLine(
    core::Instant<core::ms> now) const noexcept
{
    if (asked_ && now - *asked_ < core::Delay<core::ms>{kBtProbePeriodMs}) {
        return std::nullopt;
    }
    return BtJobLine{kAtAskA2dp};
}

// uses-cert: stamp GOLD F886-C648-2D94-78D8
bool BtA2dpProbe::hasPassed(core::Instant<core::ms> now,
                            core::Delay<core::ms> wait) const noexcept
{
    return now - since_ >= wait;
}

// uses-cert: stamp GOLD 2198-5567-8EAE-E17B
A2dpState BtA2dpProbe::state() const noexcept { return tracker_.state(); }

// uses-cert: stamp GOLD 7422-F835-3132-D787
bool BtA2dpProbe::isFree(core::Instant<core::ms> now) const noexcept
{
    return state() == A2dpState::Standby ||
           hasPassed(now, core::Delay<core::ms>{kBtIdleWaitMs});
}

// uses-cert: stamp GOLD 0241-8138-55D3-4CB0
bool BtA2dpProbe::isSettled(core::Instant<core::ms> now) const noexcept
{
    return settled_ || hasPassed(now, core::Delay<core::ms>{kBtStreamWaitMs});
}

// uses-cert: stamp GOLD 433E-E2DD-87F9-5304
bool BtA2dpProbe::isLinked() const noexcept
{
    return tracker_.canStartAudio() || state() == A2dpState::Streaming;
}

// uses-cert: stamp GOLD B819-1618-F242-E1DC
bool BtA2dpProbe::hasGivenUp() const noexcept
{
    return tried_ && state() == A2dpState::Standby;
}

}  // namespace bt1058
