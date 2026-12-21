// uses-cert: stamp-file GOLD 612B-05F0-27D4-8C66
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
#include "dsp/dsp_error.hpp"
#include "dsp/dsp_pins.hpp"
#include "dsp/dsp_run_state.hpp"
#include "dsp/program_image.hpp"
#include "dsp/program_loader.hpp"
#include "dsp/run_state.hpp"

namespace dsp {

/// Where the service stands.
enum class DspState : std::uint8_t {
    AnalogOff,
    Booting,
    Loading,
    Running,
    Failed,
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

/// One attempt for each time the analog supply comes on. step() and
/// running() use the SPI bus, so they belong to the task that owns it;
/// state(), lastError() and heartbeat() may be asked from any task.
// uses-cert: stamp GOLD 71A2-014F-E684-0825
class DspService final : public IDspRunState {
public:
    /// Starts in AnalogOff and touches nothing.
    // uses-cert: stamp GOLD BAF8-B0EB-ABB2-EB86
    explicit DspService(DspServicePorts ports) noexcept
        : ports_(ports), runState_(ports.registers) {}

    /// One cooperative tick. The first tick that sees the supply on runs the
    /// whole bring-up, blocking until it ends in Running or Failed. A tick
    /// that sees the supply off goes back to AnalogOff and releases the start
    /// pins: once for each loss of the supply, the first tick included. A
    /// release that fails is tried again at the next tick.
    void step();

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

    /// True only in Running, with the supply on and a healthy core read now.
    [[nodiscard]] bool running() const override;

private:
    void goOff();
    void bringUp();
    std::expected<void, DspError> download(Esp32I2s option);
    void conclude(const std::expected<void, DspError>& outcome);

    DspServicePorts ports_;
    DspRunState runState_;
    std::atomic<DspState> state_{DspState::AnalogOff};
    std::atomic<std::optional<DspError>> lastError_{};
    std::atomic<std::uint32_t> heartbeat_{0};
    bool pinsReleased_ = false;
};

}  // namespace dsp
