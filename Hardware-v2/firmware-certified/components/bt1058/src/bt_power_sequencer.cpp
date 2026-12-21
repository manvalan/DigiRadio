// uses-cert: stamp-file GOLD BE07-256F-FD31-F6E8
/// @file
/// Power-up sequence of the BT1058.

#include "bt1058/bt_power_sequencer.hpp"

#include <cstdint>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 7A46-AE54-1037-E37B
BtPowerSequencer::BtPowerSequencer(IBtPins& pins) noexcept : pins_(pins) {}

// uses-cert: stamp GOLD BBEA-3241-5E87-6A48
void BtPowerSequencer::tick(std::uint32_t nowMs, const BtSignals& signals)
{
    if (signals.analog == AnalogState::Off) {
        powerDown();
        return;
    }
    switch (phase_) {
        case BtPhase::Off:
            startReset(nowMs);
            break;
        case BtPhase::ResetLow:
            finishReset(nowMs);
            break;
        case BtPhase::WaitingModule:
            waitForModule(nowMs, signals.module);
            break;
        case BtPhase::NoAnswer:
            waitToRetry(nowMs);
            break;
        case BtPhase::Ready:
            break;
    }
}

// uses-cert: stamp GOLD 51CE-23D1-B952-9F2D
BtPhase BtPowerSequencer::phase() const noexcept { return phase_; }

// uses-cert: stamp GOLD CC66-6A3A-7D5B-1F81
std::uint32_t BtPowerSequencer::sinceHighMs(std::uint32_t nowMs) const noexcept
{
    const bool high =
        phase_ == BtPhase::WaitingModule || phase_ == BtPhase::Ready;
    return high ? nowMs - phaseStartMs_ : 0;
}

// uses-cert: stamp GOLD 9B45-D4A8-BA37-E2AD
void BtPowerSequencer::powerDown()
{
    if (phase_ == BtPhase::Off) {
        return;
    }
    pins_.set(BtPin::Reset, BtPinMode::Float);
    pins_.set(BtPin::SysCtrl, BtPinMode::Float);
    phase_ = BtPhase::Off;
    afterFailure_ = false;
}

// uses-cert: stamp GOLD CCD7-4194-9E56-2998
void BtPowerSequencer::startReset(std::uint32_t nowMs)
{
    pins_.set(BtPin::Reset, BtPinMode::Low);
    pins_.set(BtPin::SysCtrl, BtPinMode::Low);
    phase_ = BtPhase::ResetLow;
    phaseStartMs_ = nowMs;
}

// uses-cert: stamp GOLD 1DB0-DDA4-983F-350D
void BtPowerSequencer::finishReset(std::uint32_t nowMs)
{
    if (nowMs - phaseStartMs_ < resetLowMs()) {
        return;
    }
    pins_.set(BtPin::Reset, BtPinMode::High);
    pins_.set(BtPin::SysCtrl, BtPinMode::High);
    phase_ = BtPhase::WaitingModule;
    phaseStartMs_ = nowMs;
}

// uses-cert: stamp GOLD 39A4-F1B8-0E4C-C0AA
void BtPowerSequencer::waitForModule(std::uint32_t nowMs, ModuleSignal module)
{
    if (module == ModuleSignal::Heard) {
        phase_ = BtPhase::Ready;
        afterFailure_ = false;
    } else if (nowMs - phaseStartMs_ > kBtBannerTimeoutMs) {
        phase_ = BtPhase::NoAnswer;
        phaseStartMs_ = nowMs;
        afterFailure_ = true;
    }
}

// uses-cert: stamp GOLD F926-13C4-189B-B3FE
void BtPowerSequencer::waitToRetry(std::uint32_t nowMs)
{
    if (nowMs - phaseStartMs_ >= kBtRetryPauseMs) {
        startReset(nowMs);
    }
}

// uses-cert: stamp GOLD 1FF3-93FD-7F12-399F
std::uint32_t BtPowerSequencer::resetLowMs() const noexcept
{
    return afterFailure_ ? kBtRecoveryResetLowMs : kBtResetLowMs;
}

}  // namespace bt1058
