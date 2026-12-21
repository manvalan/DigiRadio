// uses-cert: stamp-file GOLD 4B30-AD9F-4F31-F853
/// @file
/// The composition step of the ADAU1452.

#include "dsp/dsp_service.hpp"

#include <cstddef>

#include "dsp/dsp_service_constants.hpp"
#include "dsp/i2s_option.hpp"

namespace dsp {

// uses-cert: stamp GOLD 850A-1C64-FB5C-92C8
std::string_view stateToken(DspState state) noexcept
{
    return kStateTokens[static_cast<std::size_t>(state)];
}

// uses-cert: stamp GOLD 27E9-C163-D05A-3707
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
// uses-cert: stamp GOLD 3D9A-7368-91B0-5C46
void DspService::goOff()
{
    state_ = DspState::AnalogOff;
    watch_.forget();
    if (!pinsReleased_) {
        pinsReleased_ = ports_.pins.releaseAll().has_value();
    }
}

/// Checks the image, puts the chip in SPI mode and downloads the program.
// uses-cert: stamp GOLD E296-91FF-10B6-C494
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
                 .and_then([this] { return ports_.boot.enterSpiMode(); })
                 .and_then([this, option] { return download(option); }));
}

/// Loads the program as this board needs it and checks the serial port.
// uses-cert: stamp GOLD 3D0C-E041-BCAE-E6E6
std::expected<void, DspError> DspService::download(Esp32I2s option)
{
    state_ = DspState::Loading;
    return ports_.loader.load(ports_.image, i2sOverrideFor(option))
        .and_then([this, option] {
            return verifyI2sApplied(ports_.registers, option);
        });
}

/// A core lost while running is a failure like one at the start.
// uses-cert: stamp GOLD 90E3-344F-9D02-E9DE
void DspService::supervise(BootInstant now)
{
    watch_.observe(now);
    if (watch_.view().seen == CoreSeen::Lost) {
        conclude(std::unexpected(DspError::CoreNotRunning));
    }
}

/// Publishes the result of an attempt; the cause goes out before Failed.
// uses-cert: stamp GOLD 09B3-3D80-7F16-9EDB
void DspService::conclude(const std::expected<void, DspError>& outcome)
{
    if (outcome) {
        watch_.restart();
        state_ = DspState::Running;
        return;
    }
    lastError_ = outcome.error();
    state_ = DspState::Failed;
}

}  // namespace dsp
