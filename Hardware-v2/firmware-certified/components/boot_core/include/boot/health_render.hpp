// uses-cert: stamp-file GOLD 64A4-CCC1-E4CD-68D3
/// @file
/// JSON rendering of the health report, as the health endpoint sends it.
#pragma once

#include <string>
#include <string_view>

#include "boot/bt_status.hpp"
#include "boot/health_report.hpp"

namespace boot {

/// Renders the health report as one JSON object with the fields of the
/// health card. Pure: the same input always gives the same text.
[[nodiscard]] std::string renderHealth(const HealthReport& report,
                                       const BuildInfo& build);

/// Name of the state of the Bluetooth module, as the health card shows it.
[[nodiscard]] std::string_view btStatusName(BtStatus status) noexcept;

}  // namespace boot
