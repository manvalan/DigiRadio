// uses-cert: stamp-file GOLD 7AC6-05E5-E787-D08C
/// @file
/// Seam over the ESP-IDF calls that put an interrupt on the BOOT pin.
#pragma once

#include <cstdint>

#include "boot_shell/esp_values.hpp"
#include "button/edge_ring.hpp"

namespace boot_shell {

/// The edge interrupt of one pin.
// uses-cert: stamp GOLD 4A7C-9448-CF6E-C1C4
class IEspGpioIsrApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspGpioIsrApi() = default;

    /// From now every edge of the pin, both ways, is written with its time
    /// into the ring returned, which lives as long as the seam and in memory
    /// an interrupt may always reach. The pin is already an input.
    [[nodiscard]] virtual EspResult<button::EdgeRing*> watchBothEdges(
        std::uint8_t pin) = 0;
};

}  // namespace boot_shell
