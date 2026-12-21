// uses-cert: stamp-file GOLD 6985-9481-81BB-38EE
/// @file
/// Sources of sound of the radio.
#pragma once

#include <cstdint>

namespace svc {

/// Where the sound that is played comes from. The values are stored, so the
/// order is fixed: a new source goes at the end. Beep is the internal alarm
/// tone: it is never stored nor asked from outside.
enum class AudioSource : std::uint8_t { Fm, Dab, Bluetooth, Esp32, Beep };

}  // namespace svc
