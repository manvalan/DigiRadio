// uses-cert: stamp-file GOLD F8BA-49C0-A1F0-8EC0
/// @file
/// The A2DP state as an order follows it.

#include "bt1058/bt_a2dp_probe.hpp"

#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_speaker_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 20F0-C75B-8076-1316
void BtA2dpProbe::restart(core::Instant<core::ms> now) noexcept
{
    tracker_.forgetModule();
    asked_.reset();
    tried_ = false;
    settled_ = false;
    since_ = now;
}

// uses-cert: stamp GOLD 7DEB-7736-B0BD-FB4F
void BtA2dpProbe::enterStep(core::Instant<core::ms> now) noexcept
{
    since_ = now;
}

// uses-cert: stamp GOLD E489-6578-D260-BC7A
void BtA2dpProbe::onEvent(const BtEvent& event) noexcept
{
    tracker_.onEvent(event);
    if (event.kind == BtEventKind::A2dpStatus) {
        settled_ = event.number == kA2dpStatusSettled;
    }
    tried_ = tried_ || tracker_.state() == A2dpState::Connecting;
}

// uses-cert: stamp GOLD 9905-B332-22A3-46DF
void BtA2dpProbe::markAsked(core::Instant<core::ms> now) noexcept
{
    asked_ = now;
}

// uses-cert: stamp GOLD C018-0680-877A-7FC5
std::optional<BtJobLine> BtA2dpProbe::askLine(
    core::Instant<core::ms> now) const noexcept
{
    if (asked_ && now - *asked_ < core::Delay<core::ms>{kBtProbePeriodMs}) {
        return std::nullopt;
    }
    return BtJobLine{kAtAskA2dp};
}

// uses-cert: stamp GOLD 268A-1349-FBE2-A8CE
bool BtA2dpProbe::hasPassed(core::Instant<core::ms> now,
                            core::Delay<core::ms> wait) const noexcept
{
    return now - since_ >= wait;
}

// uses-cert: stamp GOLD 20E1-15F8-7448-E3FA
A2dpState BtA2dpProbe::state() const noexcept { return tracker_.state(); }

// uses-cert: stamp GOLD 6AEF-2D99-7085-1056
bool BtA2dpProbe::isFree(core::Instant<core::ms> now) const noexcept
{
    return state() == A2dpState::Standby ||
           hasPassed(now, core::Delay<core::ms>{kBtIdleWaitMs});
}

// uses-cert: stamp GOLD 20E0-87FB-89B4-672F
bool BtA2dpProbe::isSettled(core::Instant<core::ms> now) const noexcept
{
    return settled_ || hasPassed(now, core::Delay<core::ms>{kBtStreamWaitMs});
}

// uses-cert: stamp GOLD 8724-4C19-B67E-9ACB
bool BtA2dpProbe::isLinked() const noexcept
{
    return tracker_.canStartAudio() || state() == A2dpState::Streaming;
}

// uses-cert: stamp GOLD 3FED-8EBE-B40D-4C3B
bool BtA2dpProbe::hasGivenUp() const noexcept
{
    return tried_ && state() == A2dpState::Standby;
}

}  // namespace bt1058
