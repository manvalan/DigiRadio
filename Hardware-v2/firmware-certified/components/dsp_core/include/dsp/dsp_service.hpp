// uses-cert: stamp-file GOLD C871-5DC4-BD87-0990
/// @file
/// The composition step of the ADAU1452: brings the chip up once when the
/// analog supply is on. It never switches that supply, never writes an
/// EEPROM or NVS and never confirms a firmware image.
#pragma once

#include <atomic>
#include <cstdint>
#include <expected>
#include <optional>
#include <string_view>

#include "dsp/adau_boot.hpp"
#include "dsp/adau_registers.hpp"
#include "dsp/analog_power.hpp"
#include "dsp/board_options.hpp"
#include "dsp/boot_instant.hpp"
#include "dsp/core_probe_port.hpp"
#include "dsp/core_watch.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/dsp_pins.hpp"
#include "dsp/program_image.hpp"
#include "dsp/program_loader.hpp"
#include "dsp/program_setup.hpp"
#include "dsp/program_origin.hpp"

namespace dsp {

/// Where the service stands.
enum class DspState : std::uint8_t {
    AnalogOff,
    Booting,
    Loading,
    Running,
    Failed,
    /// The chip runs another program for a while: see beginMaintenance.
    Maintenance,
};

/// Stable text of the state for health.
[[nodiscard]] std::string_view stateToken(DspState state) noexcept;

/// What the service uses. All of them must outlive the service.
// uses-cert: stamp GOLD 5FBE-A669-CDEA-14EF
struct DspServicePorts {
    /// Analog supply state, only asked.
    const IAnalogPower& power;
    /// SPI-mode start of the chip.
    AdauBoot& boot;
    /// Download of the program.
    ProgramLoader& loader;
    /// The parsed program.
    const ProgramImage& image;
    /// Stored options of this board, read at each attempt.
    const IBoardOptions& options;
    /// Registers, for the checks after the download.
    const AdauRegisters& registers;
    /// Start pins, only released while the analog supply is off.
    IDspPins& pins;
};

/// What a download reports to and then completes. Both must outlive the
/// service.
// uses-cert: stamp GOLD A8FF-26FE-0C5C-5B5B
struct ProgramHooks {
    /// Told that the firmware's program is on the chip.
    IProgramOrigin& origin;
    /// Completes a downloaded program.
    IProgramSetup& setup;
};

/// One attempt for each time the analog supply comes on, then watch over
/// the running core. step() and core() belong to the task that owns the SPI
/// bus; state(), lastError() and heartbeat() may be asked from any task.
// uses-cert: stamp GOLD DC6A-0631-633F-14E9
class DspService final {
public:
    /// Starts in AnalogOff and touches nothing. The ports, the probe and the
    /// hooks must outlive the service. Each finished download tells the
    /// origin that the firmware's program is on the chip. Running is reached
    /// only after the setup has succeeded on the downloaded program.
    // uses-cert: stamp GOLD 7399-31D8-5D4C-D76A
    DspService(DspServicePorts ports, const ICoreProbe& probe,
               ProgramHooks hooks) noexcept
        : ports_(ports), watch_(probe), hooks_(hooks) {}

    /// One cooperative tick. The first tick that sees the supply on runs the
    /// whole bring-up, blocking until it ends in Running or Failed. In
    /// Running it watches the core: a lost core ends in Failed with
    /// CoreNotRunning, until the supply has been off. A tick that sees the
    /// supply off goes back to AnalogOff and releases the start pins: once
    /// for each loss of the supply, the first tick included. A release that
    /// fails is tried again at the next tick. A supply that goes during the
    /// bring-up ends it in AnalogOff, not Failed, within the same tick; the
    /// gated ports make sure that nothing is driven after it is gone.
    void step(BootInstant now);

    /// Lends the chip to another program: no watch and no reload until
    /// endMaintenance. NotPowered while the service is off. Only the task
    /// that steps the service may call it.
    [[nodiscard]] std::expected<void, DspError> beginMaintenance();

    /// Takes the chip back: the next step resets it and downloads the program
    /// as after a power-on. Nothing changes unless the chip was lent.
    void endMaintenance();

    /// What is known of the core.
    // uses-cert: stamp GOLD 9349-119D-1BF3-CD7E
    [[nodiscard]] CoreView core() const { return watch_.view(); }

    /// Where the service stands.
    // uses-cert: stamp GOLD E1DB-3BC3-685E-5CC5
    [[nodiscard]] DspState state() const noexcept { return state_.load(); }

    /// Cause of the last failed attempt, until the next attempt starts.
    // uses-cert: stamp GOLD 34A3-ED1E-5F7B-8B13
    [[nodiscard]] std::optional<DspError> lastError() const noexcept
    {
        return lastError_.load();
    }

    /// Ticks so far, for the heartbeat monitor. It may wrap.
    // uses-cert: stamp GOLD 8E3B-D848-BDC8-16C0
    [[nodiscard]] std::uint32_t heartbeat() const noexcept
    {
        return heartbeat_.load();
    }

private:
    void goOff();
    void bringUp();
    void supervise(BootInstant now);
    void conclude(const std::expected<void, DspError>& outcome);

    DspServicePorts ports_;
    CoreWatch watch_;
    ProgramHooks hooks_;
    std::atomic<DspState> state_{DspState::AnalogOff};
    std::atomic<std::optional<DspError>> lastError_{};
    std::atomic<std::uint32_t> heartbeat_{0};
    bool pinsReleased_ = false;
};

}  // namespace dsp
