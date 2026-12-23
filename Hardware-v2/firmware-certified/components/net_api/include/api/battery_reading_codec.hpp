// uses-cert: stamp-file GOLD C99A-AB47-7BE5-3739
/// @file
/// JSON of GET /api/system/battery.
#pragma once

#include <string>

#include "power/i_battery_fitment.hpp"
#include "power/power_status.hpp"

namespace api {

/// What the battery reading answers.
// uses-cert: stamp GOLD 896A-3BEB-039D-FA05
struct BatteryAnswer {
    /// The stored declaration.
    power::BatteryFitted fitted;
    /// The status of the last round of the power monitor.
    power::PowerStatus status;
};

/// {"fitted","valid","gauge","percent","percent_x256","battery_mv",
/// "charger_valid","usb","power_good","charge","charge_ma","vbat_mv",
/// "sys_mv","vbus_mv","temp","faults"}. A member whose value was not read
/// is left out, never written as zero. "percent" is the high byte of SOC
/// and may exceed 100. "usb" is VBUS_GD; "vbus_mv" is sent only with it.
/// "faults" holds the present faults of REG0C, not the latched ones.
[[nodiscard]] std::string serializeBattery(const BatteryAnswer& answer);

}  // namespace api
