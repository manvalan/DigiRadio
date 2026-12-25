// uses-cert: stamp-file GOLD C22F-E9E9-8A4B-9E38
/// @file
/// The power stores and the power side built over them.
#pragma once

#include "core/restart_pending.hpp"
#include "boot_shell/idf_nvs_api.hpp"
#include "commands/command_dispatcher.hpp"
#include "composition/power_side.hpp"
#include "listen_side.hpp"
#include "platform_side.hpp"
#include "power/power_status_cell.hpp"
#include "power_shell/nvs_analog_preference.hpp"
#include "power_shell/nvs_battery_fitment.hpp"
#include "power_shell/nvs_full_charge.hpp"

namespace firmware {

struct ServicesViews;

/// The power stores and the power side: the declared battery, the stored
/// preference, the dispatcher of the preset token and the side itself.
// uses-cert: stamp GOLD D54C-921C-C997-7316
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
    /// Whether the board is about to reboot: what may switch the analog
    /// domain on asks it first.
    const core::IRestartPending& restartPending;
};

}  // namespace firmware
