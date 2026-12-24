// uses-cert: stamp-file GOLD B902-46D2-D741-434F
/// @file
/// Seam over the ESP-IDF timer that counts microseconds since the boot.
#pragma once

#include <cstdint>

namespace boot_shell {

/// Reads the time since the boot. A read changes nothing.
// uses-cert: stamp GOLD 5D2D-A785-CA3D-4770
class IEspClockApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspClockApi() = default;

    /// Microseconds since the boot, at the moment of the read.
    [[nodiscard]] virtual std::uint64_t microsSinceBoot() const = 0;
};

}  // namespace boot_shell
