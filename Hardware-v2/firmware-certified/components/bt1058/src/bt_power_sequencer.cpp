// uses-cert: stamp-file GOLD 4378-FED3-0CE1-D53F
/// @file
/// Power-up sequence of the BT1058.

#include "bt1058/bt_power_sequencer.hpp"

#include <cstdint>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 46F3-5406-40C0-6F7A
BtPowerSequencer::BtPowerSequencer(IBtPins& pins) noexcept : pins_(pins) {}

// uses-cert: stamp GOLD 7456-54FA-58AB-6C0D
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

// uses-cert: stamp GOLD A798-FAF1-449A-3BAF
BtPhase BtPowerSequencer::phase() const noexcept { return phase_; }

// uses-cert: stamp GOLD 30D4-EE0F-C4A1-376D
core::Delay<core::ms> BtPowerSequencer::sinceHighMs(
    core::Instant<core::ms> now) const noexcept
{
    const bool high =
        phase_ == BtPhase::WaitingModule || phase_ == BtPhase::Ready;
    return high ? now - phaseStart_ : core::Delay<core::ms>{0};
}

// uses-cert: stamp GOLD D19A-03A6-B691-88AB
void BtPowerSequencer::powerDown()
{
    if (phase_ == BtPhase::Off && released_ == PinsReleased::Yes) {
        return;
    }
    pins_.set(BtPin::Reset, BtPinMode::Float);
    pins_.set(BtPin::SysCtrl, BtPinMode::Float);
    released_ = PinsReleased::Yes;
    phase_ = BtPhase::Off;
    afterFailure_ = false;
}

// uses-cert: stamp GOLD EA06-145D-6E60-CBBC
void BtPowerSequencer::startReset(core::Instant<core::ms> now)
{
    pins_.set(BtPin::Reset, BtPinMode::Low);
    pins_.set(BtPin::SysCtrl, BtPinMode::Low);
    released_ = PinsReleased::No;
    phase_ = BtPhase::ResetLow;
    phaseStart_ = now;
}

// uses-cert: stamp GOLD B883-39CA-3CA9-4620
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

// uses-cert: stamp GOLD 5500-3F52-FEEC-05D7
void BtPowerSequencer::waitForModule(core::Instant<core::ms> now,
                                     ModuleSignal module)
{
    if (module == ModuleSignal::Heard) {
        phase_ = BtPhase::Ready;
        afterFailure_ = false;
    } else if (now - phaseStart_ > core::Delay<core::ms>{kBtBannerTimeoutMs}) {
        giveUp(now);
    }
}

// uses-cert: stamp GOLD DF8B-134F-A8F3-5A37
void BtPowerSequencer::watchReady(core::Instant<core::ms> now,
                                  ModuleSignal module)
{
    if (module == ModuleSignal::Lost) {
        giveUp(now);
    }
}

// uses-cert: stamp GOLD 5713-B4C6-4772-E80D
void BtPowerSequencer::giveUp(core::Instant<core::ms> now)
{
    phase_ = BtPhase::NoAnswer;
    phaseStart_ = now;
    afterFailure_ = true;
}

// uses-cert: stamp GOLD 9D2F-B716-4C95-9672
void BtPowerSequencer::waitToRetry(core::Instant<core::ms> now)
{
    if (now - phaseStart_ >= core::Delay<core::ms>{kBtRetryPauseMs}) {
        startReset(now);
    }
}

// uses-cert: stamp GOLD B0AD-67FF-609A-3BD8
core::Delay<core::ms> BtPowerSequencer::resetLowMs() const noexcept
{
    return core::Delay<core::ms>{
        afterFailure_ ? kBtRecoveryResetLowMs : kBtResetLowMs};
}

}  // namespace bt1058
