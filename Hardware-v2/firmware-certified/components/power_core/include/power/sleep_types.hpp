// uses-cert: stamp-file GOLD 0310-1314-41D3-03D9
/// @file
/// What the long press asks the light sleep with, and why it may be
/// refused (tasto-lungo-sonno.md, 4.2).
#pragma once

#include <cstdint>
#include <optional>

#include "boot/no_access_path_policy.hpp"
#include "core/quantity.hpp"
#include "core/units.hpp"
#include "power/battery_state.hpp"
#include "power/external_power.hpp"
#include "power/power_alert.hpp"
#include "storage/ota_state.hpp"

namespace power {

/// Whether the filesystem writes now.
enum class StorageActivity : std::uint8_t {
    /// Nothing is written nor formatted.
    Quiet,
    /// A write or a format runs.
    Writing,
};

/// Why the radio does not go to sleep. The checks of planSleep come in
/// this order; the last two belong to the coordinator.
enum class SleepRefusal : std::uint8_t {
    /// The image is on trial: it never sleeps nor restarts by itself.
    TrialImage,
    /// An update is being received.
    OtaInProgress,
    /// The filesystem writes or formats.
    StorageBusy,
    /// The battery is critical: the cut-off of A decides.
    BatteryCritical,
    /// PWR_ALERT stays low once cleared: it would wake the radio again and
    /// again.
    AlertStuck,
    /// An alarm comes before the radio could wake for it.
    AlarmSoon,
    /// A switch-off is still under way.
    StillStopping,
    /// The ship mode of A owns the switch-off.
    ShipModeOwned,
};

/// What the decision of the sleep looks at, read just before it.
// uses-cert: stamp GOLD B616-AB5B-CDC0-26DE
struct SleepFacts {
    /// Whether the running image is confirmed.
    boot::ImageTrust image{boot::ImageTrust::OnTrial};
    /// Whether an update is being received.
    storage::OtaActivity ota{storage::OtaActivity::Idle};
    /// Whether the filesystem writes.
    StorageActivity storage{StorageActivity::Quiet};
    /// The latched level of the battery.
    BatteryState battery{BatteryState::Unknown};
    /// PWR_ALERT after the alerts were cleared.
    AlertState alert{AlertState::Unknown};
    /// Time until the next alarm that turns the radio on, if any.
    std::optional<core::Delay<core::s>> alarmIn;
    /// Whether an external supply feeds the board.
    ExternalPower supply{ExternalPower::Unknown};
};

/// How the radio sleeps: with no timer only the button and PWR_ALERT wake
/// it.
// uses-cert: stamp GOLD A949-8FBA-F761-BB65
struct SleepPlan {
    /// When the timer wakes the radio, if it does.
    std::optional<core::Delay<core::s>> wakeAfter;
};

}  // namespace power
