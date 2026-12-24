// uses-cert: stamp-file GOLD 8132-BD0D-41AC-7D3E
/// @file
/// Read-only source of the health report of the running board.
#pragma once

#include "boot/health_report.hpp"

namespace boot {

/// Reads the health of the board. A read changes nothing: the health
/// endpoint answers from it, and the confirm cycle decides from it.
// uses-cert: stamp GOLD EDB5-EC9D-D97B-0E47
class IHealthSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IHealthSource() = default;

    /// Health at the moment of the read.
    [[nodiscard]] virtual HealthReport report() const = 0;
};

}  // namespace boot
