// uses-cert: stamp-file GOLD 6D16-5ACF-7D4E-57E0
/// @file
/// The power stores and the power side built over them.
#pragma once

#include "boot_shell/idf_nvs_api.hpp"
#include "commands/command_dispatcher.hpp"
#include "composition/power_side.hpp"
#include "composition/wifi_sleep_keeper.hpp"
#include "listen_side.hpp"
#include "platform_side.hpp"
#include "power/power_status_cell.hpp"
#include "power_shell/nvs_analog_preference.hpp"
#include "power_shell/nvs_battery_fitment.hpp"
#include "power_shell/nvs_full_charge.hpp"

namespace firmware {

struct ServicesViews;

/// The power stores and the power side: the declared battery, the stored
/// preference, the dispatcher of the preset token, the side itself and the
/// sleep of the Wi-Fi station that follows the supply it reads.
// uses-cert: stamp GOLD BE89-1374-C124-E698
struct PowerStores {
    /// Builds the stores over the NVS seam and the side over the platform;
    /// the status cell of the views is the one the health section reads.
    PowerStores(PlatformSide& platform, boot_shell::IEspNvsApi& nvs,
                const ServicesViews& views);

    /// The declared battery, in NVS.
    power_shell::NvsBatteryFitment fitment;
    /// The full charge the app shows as 100 %, in NVS.
    power_shell::NvsFullCharge fullCharge;
    /// The automatic power-on preference, in NVS.
    power_shell::NvsAnalogPreference preference;
    /// Gives the token of the boot preset when the policy allows it.
    commands::CommandDispatcher dispatcher;
    /// Charge keeper, power monitor and analog control.
    composition::PowerSide side;
    /// The last report of the monitor, for the battery reading and health.
    power::PowerStatusCell& status;
    /// The sleep of the Wi-Fi station on VBUS: a step of the services loop
    /// right after the side, over the report the side has just published.
    composition::WifiSleepKeeper wifiSleep;
};

}  // namespace firmware
