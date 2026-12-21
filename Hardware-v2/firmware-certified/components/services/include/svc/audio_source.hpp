// uses-cert: stamp-file GOLD A7BB-E21F-8B67-3B4D
/// @file
/// Sources of sound of the radio.
#pragma once

#include <cstdint>

namespace svc {

/// Where the sound that is played comes from.
enum class AudioSource : std::uint8_t {Fm, Dab, Bluetooth, Esp32};

}  // namespace svc
