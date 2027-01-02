// uses-cert: stamp-file GOLD E48C-1195-45FC-B83D
/// @file
/// Fixture of check_toslink_register_users.cmake, never compiled: a second
/// writer of TX_PWR beside ToslinkPower, which the check must refuse.

#include "dsp/adau_registers.hpp"
#include "dsp/datasheet_register_constants.hpp"

namespace fixture {

/// Powers the optical transmitter behind the back of ToslinkPower.
// uses-cert: stamp GOLD EFC0-50D4-91A4-E32A
void powerThePin(dsp::AdauRegisters& registers)
{
    static_cast<void>(
        registers.write16(dsp::kRegSpdifTxPower, dsp::kSpdifTxPowerBit));
}

}  // namespace fixture
