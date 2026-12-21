// uses-cert: stamp-file GOLD 45B0-7A74-8B69-8026
/// @file
/// Power-up sequence of the BT1058.

#include "bt1058/bt_power_sequencer.hpp"

#include <cstdint>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD D354-01F4-CDC4-325A
BtPowerSequencer::BtPowerSequencer(IBtPins& pins) noexcept : pins_(pins) {}

// uses-cert: stamp GOLD 4185-179E-3670-3A91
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
            watchReady(nowMs, signals.module);
            break;
    }
}

// uses-cert: stamp GOLD EE4E-EDAB-F20D-775D
BtPhase BtPowerSequencer::phase() const noexcept { return phase_; }

// uses-cert: stamp GOLD 8A94-AD8B-2A2C-0F20
std::uint32_t BtPowerSequencer::sinceHighMs(std::uint32_t nowMs) const noexcept
{
    const bool high =
        phase_ == BtPhase::WaitingModule || phase_ == BtPhase::Ready;
    return high ? nowMs - phaseStartMs_ : 0;
}

// uses-cert: stamp GOLD 0325-D0BF-0E03-EF63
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

// uses-cert: stamp GOLD 35DE-517E-EC99-9145
void BtPowerSequencer::startReset(std::uint32_t nowMs)
{
    pins_.set(BtPin::Reset, BtPinMode::Low);
    pins_.set(BtPin::SysCtrl, BtPinMode::Low);
    released_ = PinsReleased::No;
    phase_ = BtPhase::ResetLow;
    phaseStartMs_ = nowMs;
}

// uses-cert: stamp GOLD DB2D-E58E-327E-513E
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

// uses-cert: stamp GOLD 8910-E2B1-8A8A-9C0F
void BtPowerSequencer::waitForModule(std::uint32_t nowMs, ModuleSignal module)
{
    if (module == ModuleSignal::Heard) {
        phase_ = BtPhase::Ready;
        afterFailure_ = false;
    } else if (nowMs - phaseStartMs_ > kBtBannerTimeoutMs) {
        giveUp(nowMs);
    }
}

// uses-cert: stamp GOLD C107-6484-DB69-D2C7
void BtPowerSequencer::watchReady(std::uint32_t nowMs, ModuleSignal module)
{
    if (module == ModuleSignal::Lost) {
        giveUp(nowMs);
    }
}

// uses-cert: stamp GOLD 11F1-3705-4808-65FB
void BtPowerSequencer::giveUp(std::uint32_t nowMs)
{
    phase_ = BtPhase::NoAnswer;
    phaseStartMs_ = nowMs;
    afterFailure_ = true;
}

// uses-cert: stamp GOLD A21D-34AC-34DA-2B60
void BtPowerSequencer::waitToRetry(std::uint32_t nowMs)
{
    if (nowMs - phaseStartMs_ >= kBtRetryPauseMs) {
        startReset(nowMs);
    }
}

// uses-cert: stamp GOLD FAD4-7A56-9556-A471
std::uint32_t BtPowerSequencer::resetLowMs() const noexcept
{
    return afterFailure_ ? kBtRecoveryResetLowMs : kBtResetLowMs;
}

}  // namespace bt1058
