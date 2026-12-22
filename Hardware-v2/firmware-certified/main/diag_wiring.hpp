// uses-cert: stamp-file GOLD AA9C-4931-98B6-CE79
/// @file
/// The peripheral checks of the diagnostics that this image composes.
#pragma once

namespace firmware {

struct Diagnostics;

/// Registers every peripheral check this image composes, before the tasks
/// that feed them start. A refused registration makes the peripheral summary
/// fail; the boot goes on. The power checks must exist.
void registerPeripheralChecks(Diagnostics& diagnostics);

}  // namespace firmware
