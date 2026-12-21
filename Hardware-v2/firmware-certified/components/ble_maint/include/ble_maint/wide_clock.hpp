// uses-cert: stamp-file GOLD B065-DC8A-91F8-25A9
/// @file
/// Clock of the maintenance link: milliseconds on 64 bits, so that it never
/// wraps while a wait is running.
#pragma once

#include <cstdint>

namespace ble_maint {

/// Source of the uptime on 64 bits. The 32-bit clock of the boot path wraps
/// after about 49.7 days, which would stretch a wait of the brute-force guard
/// to weeks; this one does not wrap in the life of the board. A read changes
/// nothing.
// uses-cert: stamp GOLD 7352-BB96-6A6F-42E8
class IWideClock {
public:
    /// Lets the concrete clock release its resources.
    virtual ~IWideClock() = default;

    /// Milliseconds since the boot, at the moment of the read.
    [[nodiscard]] virtual std::uint64_t nowMs() const = 0;
};

}  // namespace ble_maint
