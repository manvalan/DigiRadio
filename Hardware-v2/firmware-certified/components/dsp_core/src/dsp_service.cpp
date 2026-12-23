// uses-cert: stamp-file GOLD C7DC-4650-C5CD-21B9
/// @file
/// The composition step of the ADAU1452.

#include "dsp/dsp_service.hpp"

#include <cstddef>
#include <utility>

#include "dsp/audio_constants.hpp"
#include "dsp/dsp_service_constants.hpp"
#include "dsp/healthy_read.hpp"
#include "dsp/i2s_option.hpp"

namespace dsp {

namespace {

/// Loads the program as this board needs it, checks the serial port and then
/// completes the program.
// uses-cert: stamp GOLD 0B24-DFEA-1009-6BE2
std::expected<void, DspError> download(
    const DspServicePorts& ports, const ProgramHooks& hooks,
    Esp32I2s option)
{
    const ImagePatch patch{i2sOverrideFor(option), kStartSilent};
    return ports.loader.load(ports.image, patch)
        .and_then([&ports, &hooks, option] {
            hooks.origin.firmwareLoaded();
            return verifyI2sApplied(ports.registers, option);
        })
        .and_then([&hooks] { return hooks.setup.apply(); });
}

}  // namespace

// uses-cert: stamp GOLD 850A-1C64-FB5C-92C8
std::string_view stateToken(DspState state) noexcept
{
    return kStateTokens[static_cast<std::size_t>(state)];
}

/// A start that did not find the core running read the last word of it; else
/// the probe did, at the setup or in the supervision.
// uses-cert: stamp GOLD EE40-8217-6C7D-892A
CoreView DspService::core() const
{
    CoreView view = watch_.view();
    const ChipWords start = ports_.loader.startWords();
    view.words.pll = start.pll;
    const bool startedRunning = start.status
        && isRunningState(std::to_underlying(*start.status));
    if (!startedRunning) {
        view.words.status = start.status;
    }
    return view;
}

// uses-cert: stamp GOLD D495-E297-6EED-A6D3
void DspService::step(BootInstant now)
{
    ++heartbeat_;
    if (!ports_.power.analogOn()) {
        goOff();
        return;
    }
    if (state() == DspState::AnalogOff || state() == DspState::Booting) {
        bringUp();
    } else if (state() == DspState::Running) {
        supervise(now);
    }
}

// uses-cert: stamp GOLD A932-5623-823C-B52F
std::expected<void, DspError> DspService::beginMaintenance()
{
    if (state() == DspState::AnalogOff) {
        return std::unexpected(DspError::NotPowered);
    }
    watch_.forget();
    state_ = DspState::Maintenance;
    return {};
}

// uses-cert: stamp GOLD 66EF-6F3A-7920-F330
void DspService::endMaintenance()
{
    if (state() == DspState::Maintenance) {
        state_ = DspState::Booting;
    }
}

/// Nothing may drive 3.3 V into the unpowered chip: the pins float. The SPI
/// lines are the shared bus and the analog gate of the board (chapter 2), so
/// they are left alone here.
// uses-cert: stamp GOLD 28AC-FA5B-0D3D-7A6F
void DspService::goOff()
{
    state_ = DspState::AnalogOff;
    watch_.forget();
    if (!pinsReleased_) {
        pinsReleased_ = ports_.pins.releaseAll().has_value();
    }
}

/// Checks the image, puts the chip in SPI mode and downloads the program.
// uses-cert: stamp GOLD DE8B-8A21-4CA3-F09C
void DspService::bringUp()
{
    // From here on the pins may be driven again.
    pinsReleased_ = false;
    lastError_ = std::nullopt;
    watch_.forget();
    state_ = DspState::Booting;
    const Esp32I2s option =
        resolveEspI2sSetting(ports_.options.espI2s()).value;
    conclude(checkImageSetsSerialByte50(ports_.image)
                 .and_then([this] {
                     return checkImageSetsCells(
                         ports_.image, kStartSilent.cells);
                 })
                 .and_then([this] { return ports_.boot.enterSpiMode(); })
                 .and_then([this, option] {
                     state_ = DspState::Loading;
                     return download(ports_, hooks_, option);
                 }));
}

/// A core lost while running is a failure like one at the start.
// uses-cert: stamp GOLD E9F4-B59E-13EB-E1E7
void DspService::supervise(BootInstant now)
{
    watch_.observe(now);
    if (watch_.view().seen == CoreSeen::Lost) {
        conclude(std::unexpected(DspError::CoreNotRunning));
    }
}

/// Publishes the result of an attempt; the cause goes out before Failed. A
/// supply lost meanwhile is no failure of the chip, whatever the attempt
/// says: the service is off and lets go of the pins at once.
// uses-cert: stamp GOLD 6963-2491-797E-51CD
void DspService::conclude(const std::expected<void, DspError>& outcome)
{
    if (!ports_.power.analogOn()) {
        goOff();
        return;
    }
    if (outcome) {
        watch_.restart();
        state_ = DspState::Running;
        return;
    }
    lastError_ = outcome.error();
    state_ = DspState::Failed;
}

}  // namespace dsp
