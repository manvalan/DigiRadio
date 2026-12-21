// uses-cert: stamp-file GOLD 6028-CCF3-35A9-F948
/// @file
/// Power-up sequence of the BT1058: pins, waits and the sign of life.
#pragma once

#include <cstdint>

#include "bt1058/bt_pins.hpp"

namespace bt1058 {

/// Whether the analog supply of the module is on. The sequencer never turns
/// it on: it only follows it.
enum class AnalogState { Off, On };

/// Whether the module has said it is alive since the pins went high: its
/// banner, or OK to an AT.
enum class ModuleSignal { Silent, Heard };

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
/// nothing: both pins are released.
// uses-cert: stamp GOLD 52A0-93D3-D177-6836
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
    [[nodiscard]] std::uint32_t resetLowMs() const noexcept;

    IBtPins& pins_;
    BtPhase phase_ = BtPhase::Off;
    std::uint32_t phaseStartMs_ = 0;
    bool afterFailure_ = false;
};

}  // namespace bt1058
