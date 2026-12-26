// uses-cert: stamp-file GOLD 88C2-B14E-202D-8E4F
/// @file
/// The power stores and the power side built over them.
#pragma once

#include "core/restart_pending.hpp"
#include "boot_shell/idf_nvs_api.hpp"
#include "commands/command_dispatcher.hpp"
#include "composition/power_side.hpp"
#include "listen_side.hpp"
#include "platform_side.hpp"
#include "power/gauge_at_start.hpp"
#include "power/gauged_battery_fitment.hpp"
#include "power/power_status_cell.hpp"
#include "power_shell/nvs_analog_preference.hpp"
#include "power_shell/nvs_battery_fitment.hpp"
#include "power_shell/nvs_full_charge.hpp"

namespace firmware {

struct ServicesViews;

/// The declared battery: as stored, and as a board without a gauge must
/// read it (batteria-senza-misuratore.md).
// uses-cert: stamp GOLD 8C66-3793-B032-D30E
struct DeclaredBattery {
    /// The store over the NVS seam; the guard is built over it.
    // uses-cert: stamp GOLD CF6E-2385-5280-4B11
    explicit DeclaredBattery(boot_shell::IEspNvsApi& nvs) noexcept
        : stored(nvs), managed(stored, seen)
    {
    }

    /// The declaration in NVS, as the person left it.
    power_shell::NvsBatteryFitment stored;
    /// Whether the gauge answered since the boot; the power side tells it.
    power::GaugeAtStart seen;
    /// The declaration the charge and the routes follow: No while the
    /// gauge has not answered.
    power::GaugedBatteryFitment managed;
};

/// The power stores and the power side: the declared battery, the stored
/// preference, the dispatcher of the preset token and the side itself.
// uses-cert: stamp GOLD DCDE-24EE-45B3-9B99
struct PowerStores {
    /// Builds the stores over the NVS seam and the side over the platform;
    /// the status cell of the views is the one the health section reads.
    PowerStores(PlatformSide& platform, boot_shell::IEspNvsApi& nvs,
                const ServicesViews& views);

    /// The declared battery, in NVS and as the charge follows it.
    DeclaredBattery fitment;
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
