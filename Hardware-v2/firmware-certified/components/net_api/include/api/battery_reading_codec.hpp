// uses-cert: stamp-file GOLD 0909-7F9B-9D8B-822B
/// @file
/// JSON of GET /api/system/battery.
#pragma once

#include <optional>
#include <string>

#include "power/charge_decision.hpp"
#include "power/full_charge.hpp"
#include "power/i_battery_fitment.hpp"
#include "power/power_status.hpp"

namespace api {

/// What the battery reading answers.
// uses-cert: stamp GOLD 5F98-E647-457A-D588
struct BatteryAnswer {
    /// The stored declaration.
    power::BatteryFitted fitted;
    /// The status of the last round of the power monitor.
    power::PowerStatus status;
    /// What the charge keeper decided at that round; nothing before it.
    std::optional<power::ChargeDecision> charge{};
    /// The recorded full charge; nothing while none is.
    std::optional<power::FullCharge> full{};
};

/// {"fitted","valid","gauge","percent","percent_x256","battery_mv",
/// "charger_valid","usb","power_good","charge","charge_ma","vbat_mv",
/// "sys_mv","vbus_mv","temp","faults"}. A member whose value was not read
/// is left out, never written as zero. "percent" is the high byte of SOC
/// and may exceed 100. "usb" is VBUS_GD; "vbus_mv" is sent only with it.
/// "faults" holds the present faults of REG0C, not the latched ones. The
/// members of battery_management_codec.hpp follow the charger, the gauge
/// and the keeper.
[[nodiscard]] std::string serializeBattery(const BatteryAnswer& answer);

}  // namespace api
