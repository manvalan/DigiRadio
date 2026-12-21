// uses-cert: stamp-file GOLD 283B-8B51-193F-7382
/// @file
/// JSON rendering of the health report, as the health endpoint sends it.
#pragma once

#include <string>

#include "boot/app_identity.hpp"
#include "boot/health_report.hpp"

namespace boot {

/// Renders the health report as one JSON object with the fields of the
/// health card. Pure: the same input always gives the same text.
[[nodiscard]] std::string renderHealth(const HealthReport& report,
                                       const BuildInfo& build);

/// The same card with the members the app requires added after it: status,
/// fw, serialNumber and chips. No member of the card changes.
[[nodiscard]] std::string renderHealth(const HealthReport& report,
                                       const BuildInfo& build,
                                       const AppIdentity& identity);

}  // namespace boot
