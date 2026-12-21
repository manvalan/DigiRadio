// uses-cert: stamp-file GOLD ED90-B020-1AC3-DAFC
/// @file
/// Power-up sequence of the BT1058: pins, waits and the sign of life.
#pragma once

#include <cstdint>

#include "bt1058/bt_pins.hpp"

namespace bt1058 {

/// Whether the analog supply of the module is on. The sequencer never turns
/// it on: it only follows it.
enum class AnalogState { Off, On };

/// What the module has shown since the last step: nothing, a sign of life
/// (its banner, or OK to an AT), or, once ready, that it stopped answering.
enum class ModuleSignal { Silent, Heard, Lost };

/// Where the sequence is.
enum class BtPhase {
    /// The analog supply is off and the pins are released.
    Off,
    /// RESET and SYS_CTRL are driven low.
    ResetLow,
    /// The pins are high and the module has not said anything yet.
    WaitingModule,
    /// The module said it is alive.
    Ready,
    /// The module did not answer in time; the sequence waits to try again.
    NoAnswer,
};

/// What the sequencer reads at each step.
// uses-cert: stamp GOLD 6B47-5292-1901-D95E
struct BtSignals {
    /// State of the analog supply.
    AnalogState analog;
    /// Whether the module was heard.
    ModuleSignal module;
};

/// Drives the module through reset and power-up, on the time it is given
/// (32-bit milliseconds, with wrap). With the analog supply off it drives
/// nothing: both pins are released, from the very first step.
// uses-cert: stamp GOLD 830D-52B1-031E-1FC9
class BtPowerSequencer {
public:
    /// Works on the pins, which must outlive it.
    explicit BtPowerSequencer(IBtPins& pins) noexcept;

    /// Moves the sequence on to the time and the signals.
    void tick(std::uint32_t nowMs, const BtSignals& signals);

    /// Where the sequence is.
    [[nodiscard]] BtPhase phase() const noexcept;

    /// Milliseconds since the pins went high; zero outside WaitingModule
    /// and Ready.
    [[nodiscard]] std::uint32_t sinceHighMs(std::uint32_t nowMs) const noexcept;

private:
    void powerDown();
    void startReset(std::uint32_t nowMs);
    void finishReset(std::uint32_t nowMs);
    void waitForModule(std::uint32_t nowMs, ModuleSignal module);
    void waitToRetry(std::uint32_t nowMs);
    void watchReady(std::uint32_t nowMs, ModuleSignal module);
    void giveUp(std::uint32_t nowMs);
    [[nodiscard]] std::uint32_t resetLowMs() const noexcept;

    /// Whether the pins have been released since the last power-down.
    enum class PinsReleased { No, Yes };

    IBtPins& pins_;
    BtPhase phase_ = BtPhase::Off;
    PinsReleased released_ = PinsReleased::No;
    std::uint32_t phaseStartMs_ = 0;
    bool afterFailure_ = false;
};

}  // namespace bt1058
