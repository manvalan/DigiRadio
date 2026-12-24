// uses-cert: stamp-file GOLD D91A-AC3C-EE2F-09F5
/// @file
/// The members of GET /api/system/battery that the battery management adds:
/// what feeds the charger and how it is limited, how the gauge is kept,
/// the time left and what the charge keeper decided. A value that was not
/// read is left out, never written as zero.
#pragma once

#include <optional>

#include "api/json_builder.hpp"
#include "power/charge_decision.hpp"
#include "power/full_charge.hpp"
#include "power/max17048.hpp"
#include "power/power_status.hpp"

namespace api {

/// "input_type", then "thermal_reg" and "input_limit" when the regulation
/// was read.
void addChargerManagement(JsonBuilder& body,
                          const power::ChargerReading& reading);

/// "percent_display", "gauge_setup", "gauge_alerts" when the flags were
/// read, "rate_mpct_h" when the rate was, and "time_to_empty_s" or
/// "time_to_full_s" when batteryRuntime() gives one for the input.
void addGaugeManagement(JsonBuilder& body, const power::BatteryLevel& level,
                        std::optional<power::VbusPresence> input,
                        const std::optional<power::FullCharge>& full);

/// "charge_enable", "hold_reason", "reapplied", "die_rule", and "die_c"
/// when the die was read.
void addKeeperDecision(JsonBuilder& body,
                       const power::ChargeDecision& decision);

}  // namespace api
