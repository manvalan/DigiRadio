// uses-cert: stamp-file GOLD 8EAB-0628-34F1-6A6B
/// @file
/// The composition step of the ADAU1452.

#include "dsp/dsp_service.hpp"

#include <cstddef>

#include "dsp/audio_constants.hpp"
#include "dsp/dsp_service_constants.hpp"
#include "dsp/i2s_option.hpp"

namespace dsp {

namespace {

/// Loads the program as this board needs it and checks the serial port.
// uses-cert: stamp GOLD 5070-03A7-7B93-F0CE
std::expected<void, DspError> download(
    const DspServicePorts& ports, Esp32I2s option)
{
    const ImagePatch patch{i2sOverrideFor(option), kStartSilent};
    return ports.loader.load(ports.image, patch)
        .and_then([&ports, option] {
            return verifyI2sApplied(ports.registers, option);
        });
}

}  // namespace

// uses-cert: stamp GOLD 850A-1C64-FB5C-92C8
std::string_view stateToken(DspState state) noexcept
{
    return kStateTokens[static_cast<std::size_t>(state)];
}

// uses-cert: stamp GOLD B2C8-4CCD-DED8-2E3F
void DspService::step(BootInstant now)
{
    ++heartbeat_;
    if (!ports_.power.analogOn()) {
        goOff();
        return;
    }
    if (state() == DspState::AnalogOff) {
        bringUp();
    } else if (state() == DspState::Running) {
        supervise(now);
    }
}

/// Nothing may drive 3.3 V into the unpowered chip: the pins float. The SPI
/// lines are the shared bus and the analog gate of the board (chapter 2), so
/// they are left alone here.
// uses-cert: stamp GOLD 982E-C34D-F965-4CB0
void DspService::goOff()
{
    state_ = DspState::AnalogOff;
    watch_.forget();
    if (!pinsReleased_) {
        pinsReleased_ = ports_.pins.releaseAll().has_value();
    }
}

/// Checks the image, puts the chip in SPI mode and downloads the program.
// uses-cert: stamp GOLD 6CF4-2207-0556-0B3A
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
                     return download(ports_, option);
                 }));
}

/// A core lost while running is a failure like one at the start.
// uses-cert: stamp GOLD 9040-AAEE-1543-E040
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
// uses-cert: stamp GOLD 71FB-8BAF-6B65-E7FE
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
