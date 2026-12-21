// uses-cert: stamp-file GOLD FD15-AB3D-A8A9-3B8E
/// @file
/// Audio sources of the radio.
#pragma once

#include <cstdint>

namespace svc {

/// The input the listener hears.
enum class AudioSource : std::uint8_t { Fm, Dab, Bluetooth, Esp32 };

}  // namespace svc
