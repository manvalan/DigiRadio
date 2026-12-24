// uses-cert: stamp-file GOLD 3753-2948-4C9A-6B07
/// @file
/// Power-up sequence of the BT1058.

#include "bt1058/bt_power_sequencer.hpp"

#include <cstdint>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 66F9-0152-4598-D630
BtPowerSequencer::BtPowerSequencer(IBtPins& pins) noexcept : pins_(pins) {}

// uses-cert: stamp GOLD 19F5-8B6D-D579-9265
void BtPowerSequencer::tick(core::Instant<core::ms> now, const BtSignals& seen)
{
    if (seen.analog == AnalogState::Off) {
        powerDown();
        return;
    }
    switch (phase_) {
        case BtPhase::Off:
            startReset(now);
            break;
        case BtPhase::ResetLow:
            finishReset(now);
            break;
        case BtPhase::WaitingModule:
            waitForModule(now, seen.module);
            break;
        case BtPhase::NoAnswer:
            waitToRetry(now);
            break;
        case BtPhase::Ready:
            watchReady(now, seen.module);
            break;
    }
}

// uses-cert: stamp GOLD 75C3-9334-4D98-720E
BtPhase BtPowerSequencer::phase() const noexcept { return phase_; }

// uses-cert: stamp GOLD F3E2-5B6C-B8B3-A23F
core::Delay<core::ms> BtPowerSequencer::sinceHighMs(
    core::Instant<core::ms> now) const noexcept
{
    const bool high =
        phase_ == BtPhase::WaitingModule || phase_ == BtPhase::Ready;
    return high ? now - phaseStart_ : core::Delay<core::ms>{0};
}

// uses-cert: stamp GOLD 6930-98DB-8FFC-9656
void BtPowerSequencer::powerDown()
{
    if (phase_ == BtPhase::Off && released_ == PinsReleased::Yes) {
        return;
    }
    pins_.set(BtPin::Reset, BtPinMode::Float);
    pins_.set(BtPin::SysCtrl, BtPinMode::Float);
    released_ = PinsReleased::Yes;
    phase_ = BtPhase::Off;
    backoff_.reset();
}

// uses-cert: stamp GOLD AB0D-D28E-0BB5-8547
void BtPowerSequencer::startReset(core::Instant<core::ms> now)
{
    pins_.set(BtPin::Reset, BtPinMode::Low);
    pins_.set(BtPin::SysCtrl, BtPinMode::Low);
    released_ = PinsReleased::No;
    phase_ = BtPhase::ResetLow;
    phaseStart_ = now;
}

// uses-cert: stamp GOLD F01E-33F2-0093-BF8E
void BtPowerSequencer::finishReset(core::Instant<core::ms> now)
{
    if (now - phaseStart_ < resetLowMs()) {
        return;
    }
    pins_.set(BtPin::Reset, BtPinMode::High);
    pins_.set(BtPin::SysCtrl, BtPinMode::High);
    phase_ = BtPhase::WaitingModule;
    phaseStart_ = now;
}

// uses-cert: stamp GOLD 888D-1958-60F5-2638
void BtPowerSequencer::waitForModule(core::Instant<core::ms> now,
                                     ModuleSignal module)
{
    if (module == ModuleSignal::Heard) {
        phase_ = BtPhase::Ready;
        backoff_.reset();
    } else if (now - phaseStart_ > core::Delay<core::ms>{kBtBannerTimeoutMs}) {
        giveUp(now);
    }
}

// uses-cert: stamp GOLD 5334-A059-421A-EF17
void BtPowerSequencer::watchReady(core::Instant<core::ms> now,
                                  ModuleSignal module)
{
    if (module == ModuleSignal::Lost) {
        giveUp(now);
    }
}

// uses-cert: stamp GOLD 9BCA-B7CB-993F-65CE
void BtPowerSequencer::giveUp(core::Instant<core::ms> now)
{
    phase_ = BtPhase::NoAnswer;
    phaseStart_ = now;
    backoff_.grow();
}

// uses-cert: stamp GOLD 6211-569A-855C-B6C3
void BtPowerSequencer::waitToRetry(core::Instant<core::ms> now)
{
    if (now - phaseStart_ >= backoff_.pause()) {
        startReset(now);
    }
}

// uses-cert: stamp GOLD 4592-1EBF-F1F7-78C8
core::Delay<core::ms> BtPowerSequencer::resetLowMs() const noexcept
{
    return core::Delay<core::ms>{
        backoff_.hasFailed() ? kBtRecoveryResetLowMs : kBtResetLowMs};
}

}  // namespace bt1058
