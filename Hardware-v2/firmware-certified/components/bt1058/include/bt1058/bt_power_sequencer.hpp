// uses-cert: stamp-file GOLD 8757-BB37-D633-827E
/// @file
/// Power-up sequence of the BT1058: pins, waits and the sign of life.
#pragma once

#include <cstdint>

#include "bt1058/bt_backoff.hpp"
#include "bt1058/bt_pins.hpp"
#include "core/point.hpp"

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
// uses-cert: stamp GOLD 72DA-395F-DCB7-BCC2
struct BtSignals {
    /// State of the analog supply.
    AnalogState analog;
    /// Whether the module was heard.
    ModuleSignal module;
};

/// Drives the module through reset and power-up, on the instant it is
/// given. With the analog supply off it drives nothing: both pins are
/// released, from the very first step.
// uses-cert: stamp GOLD ABA9-8BB7-6FDF-53A2
class BtPowerSequencer {
public:
    /// Works on the pins, which must outlive it.
    explicit BtPowerSequencer(IBtPins& pins) noexcept;

    /// Moves the sequence on to the time and the signals.
    void tick(core::Instant<core::ms> now, const BtSignals& seen);

    /// Where the sequence is.
    [[nodiscard]] BtPhase phase() const noexcept;

    /// Time since the pins went high; zero outside WaitingModule
    /// and Ready.
    [[nodiscard]] core::Delay<core::ms> sinceHighMs(
        core::Instant<core::ms> now) const noexcept;

private:
    void powerDown();
    void startReset(core::Instant<core::ms> now);
    void finishReset(core::Instant<core::ms> now);
    void waitForModule(core::Instant<core::ms> now, ModuleSignal module);
    void waitToRetry(core::Instant<core::ms> now);
    void watchReady(core::Instant<core::ms> now, ModuleSignal module);
    void giveUp(core::Instant<core::ms> now);
    [[nodiscard]] core::Delay<core::ms> resetLowMs() const noexcept;

    /// Whether the pins have been released since the last power-down.
    enum class PinsReleased { No, Yes };

    IBtPins& pins_;
    BtPhase phase_ = BtPhase::Off;
    PinsReleased released_ = PinsReleased::No;
    core::Instant<core::ms> phaseStart_{core::Delay<core::ms>{0}};
    BtBackoff backoff_;
};

}  // namespace bt1058
