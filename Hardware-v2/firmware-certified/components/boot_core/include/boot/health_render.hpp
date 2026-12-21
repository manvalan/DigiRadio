// uses-cert: stamp-file GOLD C442-170A-0FEF-952E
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
/// fw, serialNumber, eui64 and chips. No member of the card changes.
[[nodiscard]] std::string renderHealth(const HealthReport& report,
                                       const BuildInfo& build,
                                       const AppIdentity& identity);

}  // namespace boot
