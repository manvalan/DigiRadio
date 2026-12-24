// uses-cert: stamp-file GOLD E066-6568-DF9A-82CF
/// @file
/// The power stores and the power side built over them.
#pragma once

#include "boot/restart_pending.hpp"
#include "boot_shell/idf_nvs_api.hpp"
#include "commands/command_dispatcher.hpp"
#include "composition/power_side.hpp"
#include "listen_side.hpp"
#include "platform_side.hpp"
#include "power/power_status_cell.hpp"
#include "power_shell/nvs_analog_preference.hpp"
#include "power_shell/nvs_battery_fitment.hpp"

namespace firmware {

struct ServicesViews;

/// The power stores and the power side: the declared battery, the stored
/// preference, the dispatcher of the preset token and the side itself.
// uses-cert: stamp GOLD D8F5-3C88-8A76-4E92
struct PowerStores {
    /// Builds the stores over the NVS seam and the side over the platform;
    /// the status cell of the views is the one the health section reads.
    PowerStores(PlatformSide& platform, boot_shell::IEspNvsApi& nvs,
                const ServicesViews& views);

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
    /// Whether the board is about to reboot: what may switch the analog
    /// domain on asks it first.
    const boot::IRestartPending& restartPending;

    /// What the listening side is built over; the clock and the choice come
    /// from the link and the audio side.
    [[nodiscard]] ListenSideParts listening(
        const core::IMonotonicClock& uptime,
        svc::IListenerChoice& choice) noexcept;
};

}  // namespace firmware
