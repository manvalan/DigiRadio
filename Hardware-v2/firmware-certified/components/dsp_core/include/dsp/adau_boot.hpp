// uses-cert: stamp-file GOLD CC90-C63A-FD56-2DED
/// @file
/// Start of the ADAU1452 with its slave port in SPI mode.
#pragma once

#include <expected>

#include "dsp/adau_registers.hpp"
#include "dsp/analog_power.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/dsp_pins.hpp"

namespace dsp {

/// The board ports the start needs besides the registers. All of them must
/// outlive the object that uses them.
// uses-cert: stamp GOLD 1401-82DF-391A-0367
struct BootPorts {
    /// Reset and SELFBOOT lines.
    IDspPins& pins;
    /// Waits between the steps.
    IDspDelay& delay;
    /// Analog supply state, only asked.
    const IAnalogPower& power;
};

/// Resets the chip and selects SPI on its slave port.
// uses-cert: stamp GOLD 53D2-79A4-5DDC-94F1
class AdauBoot {
public:
    /// Uses the registers and ports, which must outlive this object.
    // uses-cert: stamp GOLD 4E1E-93FD-D57C-E530
    AdauBoot(AdauRegisters& registers, BootPorts ports) noexcept
        : registers_(registers), ports_(ports) {}

    /// Resets the chip with SELFBOOT low, waits for the PLL, floats SELFBOOT
    /// and toggles the slave select. The port then stays in SPI mode until
    /// the next reset. Refuses with NotPowered, touching nothing, while the
    /// analog supply is off. The first failing step ends the sequence.
    ///
    /// Success is never a diagnostic "pass": nothing is read from the chip.
    /// The pass belongs to the loader, which reads PLL_LOCK and CORE_STATUS.
    std::expected<void, DspError> enterSpiMode();

private:
    std::expected<void, DspError> resetForSpiBoot();
    std::expected<void, DspError> toggleSlaveSelect();

    AdauRegisters& registers_;
    BootPorts ports_;
};

}  // namespace dsp
