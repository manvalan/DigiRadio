// uses-cert: stamp-file GOLD 77F9-0D1E-AE2A-C34F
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

// uses-cert: stamp GOLD 1E95-9E95-9D4D-6EF6
void DspService::step()
{
    ++heartbeat_;
    if (!ports_.power.analogOn()) {
        goOff();
        return;
    }
    if (state() == DspState::AnalogOff) {
        bringUp();
    }
}

/// Nothing may drive 3.3 V into the unpowered chip: the pins float. The SPI
/// lines are the shared bus and the analog gate of the board (chapter 2), so
/// they are left alone here.
// uses-cert: stamp GOLD 3071-752D-443C-1F47
void DspService::goOff()
{
    state_ = DspState::AnalogOff;
    if (!pinsReleased_) {
        pinsReleased_ = ports_.pins.releaseAll().has_value();
    }
}

// uses-cert: stamp GOLD FB1E-AE28-51C1-0288
bool DspService::running() const
{
    return state() == DspState::Running && ports_.power.analogOn()
        && probe_.check().has_value();
}

/// Checks the image, puts the chip in SPI mode and downloads the program.
// uses-cert: stamp GOLD E730-1B12-A9B0-DF44
void DspService::bringUp()
{
    // From here on the pins may be driven again.
    pinsReleased_ = false;
    lastError_ = std::nullopt;
    state_ = DspState::Booting;
    const Esp32I2s option =
        resolveEspI2sSetting(ports_.options.espI2s()).value;
    conclude(checkImageSetsSerialByte50(ports_.image)
                 .and_then([this] { return ports_.boot.enterSpiMode(); })
                 .and_then([this, option] { return download(option); }));
}

/// Loads the program as this board needs it and checks the serial port.
// uses-cert: stamp GOLD BE61-C779-AB3B-D444
std::expected<void, DspError> DspService::download(Esp32I2s option)
{
    state_ = DspState::Loading;
    return ports_.loader.load(ports_.image, i2sOverrideFor(option))
        .and_then([this, option] {
            return verifyI2sApplied(ports_.registers, option);
        });
}

/// Publishes the result of an attempt; the cause goes out before Failed.
// uses-cert: stamp GOLD 827B-CBBE-7CFD-CBE7
void DspService::conclude(const std::expected<void, DspError>& outcome)
{
    if (outcome) {
        state_ = DspState::Running;
        return;
    }
    lastError_ = outcome.error();
    state_ = DspState::Failed;
}

}  // namespace dsp
