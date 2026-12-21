// uses-cert: stamp-file GOLD 6C66-F404-C884-EBBF
/// @file
/// JSON rendering of the health report, as the health endpoint sends it.
#pragma once

#include <string>

#include "boot/health_report.hpp"

namespace boot {

/// Renders the health report as one JSON object with the fields of the
/// health card. Pure: the same input always gives the same text.
[[nodiscard]] std::string renderHealth(const HealthReport& report,
                                       const BuildInfo& build);

}  // namespace boot
