// uses-cert: stamp-file GOLD 01D5-D543-BD2B-615E
/// @file
/// Power-up sequence of the BT1058.

#include "bt1058/bt_power_sequencer.hpp"

#include <cstdint>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 99AF-5199-E096-F3F9
BtPowerSequencer::BtPowerSequencer(IBtPins& pins) noexcept : pins_(pins) {}

// uses-cert: stamp GOLD F27C-F158-5984-4F27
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

// uses-cert: stamp GOLD 53EA-B370-4268-618E
BtPhase BtPowerSequencer::phase() const noexcept { return phase_; }

// uses-cert: stamp GOLD 78E2-A653-E7A1-D825
core::Delay<core::ms> BtPowerSequencer::sinceHighMs(
    core::Instant<core::ms> now) const noexcept
{
    const bool high =
        phase_ == BtPhase::WaitingModule || phase_ == BtPhase::Ready;
    return high ? now - phaseStart_ : core::Delay<core::ms>{0};
}

// uses-cert: stamp GOLD 42B8-0FD3-C0B9-BDB5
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

// uses-cert: stamp GOLD E785-4DD0-18D5-D1A3
void BtPowerSequencer::startReset(core::Instant<core::ms> now)
{
    pins_.set(BtPin::Reset, BtPinMode::Low);
    pins_.set(BtPin::SysCtrl, BtPinMode::Low);
    released_ = PinsReleased::No;
    phase_ = BtPhase::ResetLow;
    phaseStart_ = now;
}

// uses-cert: stamp GOLD E864-E2F1-9C41-7F3F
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

// uses-cert: stamp GOLD 452C-4A09-60F6-0A70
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

// uses-cert: stamp GOLD 952E-9D91-7E0B-19DF
void BtPowerSequencer::watchReady(core::Instant<core::ms> now,
                                  ModuleSignal module)
{
    if (module == ModuleSignal::Lost) {
        giveUp(now);
    }
}

// uses-cert: stamp GOLD C6FC-80D9-EA76-54CB
void BtPowerSequencer::giveUp(core::Instant<core::ms> now)
{
    phase_ = BtPhase::NoAnswer;
    phaseStart_ = now;
    backoff_.grow();
}

// uses-cert: stamp GOLD 7346-AE96-BDA1-B711
void BtPowerSequencer::waitToRetry(core::Instant<core::ms> now)
{
    if (now - phaseStart_ >= backoff_.pause()) {
        startReset(now);
    }
}

// uses-cert: stamp GOLD FC68-9978-94A5-6DE4
core::Delay<core::ms> BtPowerSequencer::resetLowMs() const noexcept
{
    return core::Delay<core::ms>{
        backoff_.hasFailed() ? kBtRecoveryResetLowMs : kBtResetLowMs};
}

}  // namespace bt1058
