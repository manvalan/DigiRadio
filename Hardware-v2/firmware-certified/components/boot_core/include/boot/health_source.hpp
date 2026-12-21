// uses-cert: stamp-file GOLD 42D1-A62C-F7C7-1043
/// @file
/// Read-only source of the health report of the running board.
#pragma once

#include "boot/health_report.hpp"

namespace boot {

/// Reads the health of the board. A read changes nothing: the health
/// endpoint answers from it, and the confirm cycle decides from it.
// uses-cert: stamp GOLD B266-7FAB-81F8-4587
class IHealthSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IHealthSource() = default;

    /// Health at the moment of the read.
    [[nodiscard]] virtual HealthReport report() const = 0;
};

}  // namespace boot
