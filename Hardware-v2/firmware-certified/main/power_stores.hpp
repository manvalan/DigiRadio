// uses-cert: stamp-file GOLD 0FDB-E9E0-4852-AE69
/// @file
/// The power stores: the declared battery, the stored preference, the
/// shutdown and the power side.
#pragma once

#include <optional>

#include "boot_shell/esp_nvs_api.hpp"
#include "commands/command_dispatcher.hpp"
#include "composition/power_side.hpp"
#include "composition/orderly_shutdown.hpp"
#include "power/power_health.hpp"
#include "power/power_status_cell.hpp"
#include "power_shell/idf_power_off.hpp"
#include "power_shell/nvs_analog_preference.hpp"
#include "power_shell/nvs_battery_fitment.hpp"
#include "power_shell/nvs_shutdown_record.hpp"

namespace firmware {

struct PlatformSide;

/// What a battery that stays critical switches the board off with.
// uses-cert: stamp GOLD 72FA-DCCE-842C-772B
struct ShutdownStores {
    /// Builds the record over the NVS seam.
    // uses-cert: stamp GOLD A0AC-EC4A-628E-9837
    explicit ShutdownStores(boot_shell::IEspNvsApi& nvs) : record(nvs) {}

    /// The cause of the shutdown, in NVS, read once at the start.
    power_shell::NvsShutdownRecord record;
    /// The deep sleep that ends it.
    power_shell::IdfPowerOff sleep;
    /// The ports of the cut-off, built at the start with the image query.
    std::optional<composition::ShutdownPorts> ports;
};

/// The power stores and the power side: the declared battery, the stored
/// preference, the dispatcher of the preset token and the side itself.
// uses-cert: stamp GOLD 224E-8FA8-B3EF-CB49
struct PowerStores {
    /// Builds the stores over the NVS seam and the side over the platform;
    /// the status cell is the one the health section reads.
    PowerStores(PlatformSide& platform, boot_shell::IEspNvsApi& nvs,
                power::PowerStatusCell& cell);

    /// The declared battery, in NVS.
    power_shell::NvsBatteryFitment fitment;
    /// The automatic power-on preference, in NVS.
    power_shell::NvsAnalogPreference preference;
    /// Gives the token of the boot preset when the policy allows it.
    commands::CommandDispatcher dispatcher;
    /// Charge keeper, power monitor and analog control.
    composition::PowerSide side;
    /// The last report of the monitor, for the battery reading and health.
    power::PowerStatusCell& status;
    /// The shutdown on a battery that stays critical.
    ShutdownStores shutdown;
};

/// Loads the declared battery (an unreadable one stays No) and the cause
/// of the last shutdown, which the power member of health then tells.
void loadPowerStores(PowerStores& power, power::PowerHealth& health);

}  // namespace firmware
