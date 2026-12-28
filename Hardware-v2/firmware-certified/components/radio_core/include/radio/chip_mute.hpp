// uses-cert: stamp-file GOLD 26BA-CD36-8834-A2FC
/// @file
/// The mute of the output of the chip.
#pragma once

#include "radio/property_constants.hpp"
#include "radio/radio_hardware.hpp"

namespace radio {

/// Mutes or unmutes the application that runs; nothing when the chip is not
/// booted. A chip that refuses it keeps its sound.
void muteChip(RadioHardware& radio, AudioMute mute);

}  // namespace radio
