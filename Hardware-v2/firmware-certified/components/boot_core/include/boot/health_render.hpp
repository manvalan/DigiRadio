// uses-cert: stamp-file GOLD D883-DEB7-82F5-4EE2
/// @file
/// JSON rendering of the health report, as the health endpoint sends it.
#pragma once

#include <string>

#include "boot/app_identity.hpp"
#include "boot/health_report.hpp"
#include "boot/health_sections.hpp"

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

/// The card followed by one member for each section, in the order of
/// registration. A section that fails, or gives an empty value or one over
/// kMaxHealthSectionBytes, is written as null. So is one that would take the
/// body past kMaxHealthBodyBytes, keeping room to write the later ones as
/// null: the limit holds as long as the card leaves room for those nulls.
[[nodiscard]] std::string renderHealth(const HealthReport& report,
                                       const BuildInfo& build,
                                       const HealthSections& sections);

/// The card with the app members, followed by the sections.
[[nodiscard]] std::string renderHealth(const HealthReport& report,
                                       const BuildInfo& build,
                                       const AppIdentity& identity,
                                       const HealthSections& sections);

}  // namespace boot
