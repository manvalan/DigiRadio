// uses-cert: stamp-file GOLD C689-9D27-9813-C357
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

// uses-cert: stamp GOLD 8762-6A2E-91BC-28AE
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
// uses-cert: stamp GOLD 53AC-2433-69E4-0CB0
void DspService::goOff()
{
    state_ = DspState::AnalogOff;
    if (!pinsReleased_) {
        pinsReleased_ = ports_.pins.releaseAll().has_value();
    }
}

// uses-cert: stamp GOLD EC1A-0574-F38E-454B
bool DspService::running() const
{
    return state() == DspState::Running && ports_.power.analogOn()
        && runState_.running();
}

/// Checks the image, puts the chip in SPI mode and downloads the program.
// uses-cert: stamp GOLD 8112-97AD-1734-50A5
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
// uses-cert: stamp GOLD 03E4-90D1-C1D7-7E6E
std::expected<void, DspError> DspService::download(Esp32I2s option)
{
    state_ = DspState::Loading;
    return ports_.loader.load(ports_.image, i2sOverrideFor(option))
        .and_then([this, option] {
            return verifyI2sApplied(ports_.registers, option);
        });
}

/// Publishes the result of an attempt; the cause goes out before Failed.
// uses-cert: stamp GOLD 0C54-DF61-61FE-159D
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
