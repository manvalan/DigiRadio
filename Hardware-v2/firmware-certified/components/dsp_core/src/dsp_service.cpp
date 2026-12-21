// uses-cert: stamp-file GOLD 3BB0-1E5D-0AFA-8C53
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

// uses-cert: stamp GOLD C26A-57AE-6514-DC02
void DspService::step()
{
    ++heartbeat_;
    if (!ports_.power.analogOn()) {
        state_ = DspState::AnalogOff;
        return;
    }
    if (state() == DspState::AnalogOff) {
        bringUp();
    }
}

// uses-cert: stamp GOLD 58A2-859D-1674-0508
bool DspService::running() const
{
    return state() == DspState::Running && ports_.power.analogOn()
        && runState_.running();
}

/// Checks the image, puts the chip in SPI mode and downloads the program.
// uses-cert: stamp GOLD F64A-839C-35BB-FD1D
void DspService::bringUp()
{
    lastError_ = std::nullopt;
    state_ = DspState::Booting;
    const Esp32I2s option =
        resolveEspI2sSetting(ports_.options.espI2s()).value;
    conclude(checkImageSetsSerialByte50(ports_.image)
                 .and_then([this] { return ports_.boot.enterSpiMode(); })
                 .and_then([this, option] { return download(option); }));
}

/// Loads the program as this board needs it and checks the serial port.
// uses-cert: stamp GOLD EE5C-EF1E-3A20-63D5
std::expected<void, DspError> DspService::download(Esp32I2s option)
{
    state_ = DspState::Loading;
    return ports_.loader.load(ports_.image, i2sOverrideFor(option))
        .and_then([this, option] {
            return verifyI2sApplied(ports_.registers, option);
        });
}

/// Publishes the result of an attempt; the cause goes out before Failed.
// uses-cert: stamp GOLD 181C-7134-E682-9D3C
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
