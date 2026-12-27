// uses-cert: stamp-file GOLD 5DC4-5734-6F4F-4A70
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

/// How the radio came back after its last sleep, kept through the restart
/// (condition 2 of the Architetto).
enum class SleepReturn : std::uint8_t {
    /// A wake that restarts: the button, an alarm, or a recheck that ended.
    Slept,
    /// The port could not stop what runs.
    PrepareFailed,
    /// The recheck after a wake found the battery critical.
    BatteryCritical,
};

/// The last value of SleepReturn, for the check of a kept value.
inline constexpr SleepReturn kLastSleepReturn = SleepReturn::BatteryCritical;

/// A sleep under way, as the health shows it.
enum class SleepShown : std::uint8_t {
    /// Announced: nothing is off yet.
    Announced,
    /// The ordered switch-off and the prepare run.
    Stopping,
};

/// The sleep as the health shows it.
// uses-cert: stamp GOLD B577-6328-D48A-F7C1
struct SleepView {
    /// The sleep under way; none while awake.
    std::optional<SleepShown> shown;
    /// The last refusal, until the next sleep is announced.
    std::optional<SleepRefusal> refused;
};

}  // namespace power
