// uses-cert: stamp-file GOLD A30D-A4D6-533F-6C18
/// @file
/// Start of the ADAU1452 with its slave port in SPI mode.

#include "dsp/adau_boot.hpp"

#include <cstddef>

#include "dsp/dsp_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 6CD8-892E-8436-E694
std::expected<void, DspError> AdauBoot::enterSpiMode()
{
    if (!ports_.power.analogOn()) {
        return std::unexpected(DspError::NotPowered);
    }
    return resetForSpiBoot().and_then(
        [this] { return toggleSlaveSelect(); });
}

/// Takes the chip through reset with SELFBOOT low and lets the PLL lock.
// uses-cert: stamp GOLD 1A58-1BDE-497C-E4EA
std::expected<void, DspError> AdauBoot::resetForSpiBoot()
{
    IDspPins& pins = ports_.pins;
    return pins.holdSelfBootLow()
        .and_then([&pins] { return pins.holdReset(); })
        .and_then([this, &pins] {
            ports_.delay.waitMs(kResetLowMs);
            return pins.releaseReset();
        })
        .transform([this] { ports_.delay.waitMs(kPllLockWaitMs); });
}

/// Three dummy writes give the three slave-select pulses that move the port
/// from I2C to SPI. The chip does not acknowledge them.
// uses-cert: stamp GOLD E778-0F32-B4BB-EEC8
std::expected<void, DspError> AdauBoot::toggleSlaveSelect()
{
    for (std::size_t toggle = 0; toggle < kSpiToggleWrites; ++toggle) {
        const auto written = registers_.write16(kRegPllCtrl0, 0);
        if (!written) {
            return written;
        }
    }
    return {};
}

}  // namespace dsp
