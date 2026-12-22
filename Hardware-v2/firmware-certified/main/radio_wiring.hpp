// uses-cert: stamp-file GOLD B5B2-1D04-CB10-29C8
/// @file
/// Composition of the radio: its seams, its tuner routes and its start.
#pragma once

#include "wiring.hpp"

namespace firmware {

/// Builds the radio once the NVS and the EEPROM bus are ready and before the
/// services task shares the bus, starts its task, then gives its tuner to
/// the routes and its health to the card. No line of the chip is touched
/// until a command finds the analog side on.
void startRadio(Board& board);

}  // namespace firmware
