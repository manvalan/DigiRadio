// uses-cert: stamp-file GOLD 0052-F14C-6CBC-CE1C
/// @file
/// The transmitter enable of the optical output over the ADAU registers.

#include "dsp/toslink_enable_register.hpp"

#include <cstdint>

#include "dsp/datasheet_register_constants.hpp"

namespace dsp::mixer {

// uses-cert: stamp GOLD AB84-154B-E4A2-5D37
std::expected<OutputPower, DspError> ToslinkEnableRegister::read()
{
    return registers_.read16(kRegSpdifTxEn)
        .and_then([](std::uint16_t word)
                      -> std::expected<OutputPower, DspError> {
            if (word == kSpdifTxEnabled) {
                return OutputPower::On;
            }
            if (word == kSpdifTxDisabled) {
                return OutputPower::Off;
            }
            return std::unexpected(DspError::Unhealthy);
        });
}

// uses-cert: stamp GOLD 88AB-F262-D748-8F68
std::expected<void, DspError> ToslinkEnableRegister::write(OutputPower power)
{
    return registers_.write16(kRegSpdifTxEn,
        power == OutputPower::On ? kSpdifTxEnabled : kSpdifTxDisabled);
}

}  // namespace dsp::mixer
