// uses-cert: stamp-file GOLD 82E3-8833-F026-08A3
/// @file
/// Seam over the ESP-IDF timer that counts microseconds since the boot.
#pragma once

#include <cstdint>

namespace boot_shell {

/// Reads the time since the boot. A read changes nothing.
// uses-cert: stamp GOLD B37A-F048-E1D5-CB93
class IEspClockApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspClockApi() = default;

    /// Microseconds since the boot, at the moment of the read.
    [[nodiscard]] virtual std::uint64_t microsSinceBoot() const = 0;
};

}  // namespace boot_shell
