// uses-cert: stamp-file GOLD F2BE-9EBF-5B04-7055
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

/// Registers the checks of the radio and of its images, once, before the
/// tasks start. Without a built radio they read NotRun, so a missing radio
/// holds the confirm and shows. The registry must be started.
void registerRadioChecks(Board& board);

}  // namespace firmware
