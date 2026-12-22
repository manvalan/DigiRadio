// uses-cert: stamp-file GOLD 17F6-8498-A4FE-EB77
/// @file
/// Start of the ADAU1452 with its slave port in SPI mode.

#include "dsp/adau_boot.hpp"

#include <cstddef>

#include "dsp/dsp_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 2756-664D-A038-7001
std::expected<void, DspError> AdauBoot::enterSpiMode()
{
    if (!ports_.power.analogOn()) {
        return std::unexpected(DspError::NotPowered);
    }
    return resetForSpiBoot().and_then(
        [this] { return toggleSlaveSelect(); });
}

/// Takes the chip through reset with SELFBOOT low and lets the PLL lock.
/// SELFBOOT only matters at the rising edge of reset, so it floats after the
/// wait and the board pull-up (R53, to 3V3_AUDIO) takes it.
// uses-cert: stamp GOLD 04AD-27C4-A95D-9B8C
std::expected<void, DspError> AdauBoot::resetForSpiBoot()
{
    IDspPins& pins = ports_.pins;
    return pins.holdSelfBootLow()
        .and_then([&pins] { return pins.holdReset(); })
        .and_then([this, &pins] {
            ports_.delay.waitMs(kResetLowMs);
            return pins.releaseReset();
        })
        .and_then([this, &pins] {
            ports_.delay.waitMs(kPllLockWaitMs);
            return pins.releaseSelfBoot();
        });
}

/// Three dummy writes give the three slave-select pulses that move the port
/// from I2C to SPI. The chip does not acknowledge them.
// uses-cert: stamp GOLD 9676-88B6-03D9-5E43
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
