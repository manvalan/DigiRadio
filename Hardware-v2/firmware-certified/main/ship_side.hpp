// uses-cert: stamp-file GOLD 03D2-ED96-55FF-D15E
/// @file
/// The battery shutdown: its trace, its charger port and its job.
#pragma once

#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/idf_modem_power.hpp"
#include "composition/boot_state_trial.hpp"
#include "composition/power_side.hpp"
#include "composition/ship_mode_job.hpp"
#include "power/bq25896.hpp"
#include "power/bq25896_ship.hpp"
#include "power/remembered_trace.hpp"
#include "power/ship_mode_entry.hpp"
#include "power_shell/nvs_shutdown_trace.hpp"

namespace firmware {

struct SystemSources;

/// What the shutdown is built over. All outlive it.
// uses-cert: stamp GOLD 294F-3042-3085-D2F9
struct ShipSideParts {
    /// The NVS seam of the trace.
    boot_shell::IEspNvsApi& nvs;
    /// The charger whose BATFET is cut.
    power::Bq25896& charger;
    /// The battery latch and the analog control.
    composition::PowerSide& power;
    /// The update and the state of the running image.
    const SystemSources& system;
};

/// The trace in NVS and in memory, the shutdown bits of the charger, the
/// trial of the image, the modem saving, the sequence and its job, which
/// the services loop ticks after the power side.
// uses-cert: stamp GOLD D1FF-537A-8260-ECD1
struct ShipSide {
    /// Builds the parts; reads and writes nothing.
    explicit ShipSide(const ShipSideParts& parts) noexcept;

    /// The trace in NVS.
    power_shell::NvsShutdownTrace stored;
    /// The trace health reads; primed once before the services task.
    power::RememberedTrace trace;
    /// The shutdown bits of the charger.
    power::Bq25896Ship charger;
    /// Whether the running image is on trial.
    composition::BootStateTrial trial;
    /// The modem saving of a refused shutdown.
    boot_shell::IdfModemPower modem;
    /// The sequence of the shutdown.
    power::ShipModeEntry entry;
    /// The step of the services loop.
    composition::ShipModeJob job;
};

}  // namespace firmware
