// uses-cert: stamp-file GOLD 17D8-8190-A8A6-8989
/// @file
/// The light sleep asked by the long press: announce, ordered switch-off,
/// sleep, and what a wake does (tasto-lungo-sonno.md, 4.3 and P6).
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "composition/quiet_sequence.hpp"
#include "core/periodic.hpp"
#include "core/point.hpp"
#include "platform/sleep_port.hpp"
#include "power/i_analog_control.hpp"
#include "power/i_sleep_ask.hpp"
#include "power/i_sleep_facts.hpp"
#include "power/sleep_record.hpp"
#include "power/sleep_view.hpp"
#include "power/sleep_types.hpp"

namespace composition {

/// Where the sleep is.
enum class SleepPhase : std::uint8_t {
    /// No sleep asked, or the last one ended.
    Awake,
    /// The health says the radio goes to sleep; nothing is off yet.
    Announced,
    /// The ordered switch-off runs.
    Quieting,
    /// Woken by PWR_ALERT or by the recheck: up without a restart until the
    /// latch of the battery is fresh.
    Rechecking,
};

/// Why a sleep that was announced did not happen.
enum class SleepFailure : std::uint8_t {
    /// The supplies were still up when kSleepCutWait ran out.
    CutFailed,
    /// The port could not stop what runs.
    PrepareFailed,
};

/// What the coordinator acts through. All of it outlives it.
// uses-cert: stamp GOLD 992D-D7A9-4C40-9425
struct SleepPorts {
    /// The facts of the decision.
    const power::ISleepFacts& facts;
    /// The ordered switch-off, the only one there is.
    QuietSequence& quiet;
    /// The analog domain, read only.
    const power::IAnalogControl& analog;
    /// The light sleep of the chip.
    platform::ISleepPort& port;
    /// Keeps why the radio comes back, for the next boot.
    power::ISleepRecord& record;
    /// Where the health reads the sleep.
    power::SleepViewCell& shown;
};

/// Owns the sleep from the long press to the wake. The services loop runs
/// it, and the button asks it from the same task.
// uses-cert: stamp GOLD 2A00-C7E0-FE9D-BBDF
class SleepCoordinator final : public core::IPeriodic,
                               public power::ISleepAsk {
public:
    /// Takes the ports; touches nothing.
    explicit SleepCoordinator(const SleepPorts& ports) noexcept;

    /// The long press: announces the sleep, or says why not. Nothing is
    /// switched off yet.
    [[nodiscard]] std::expected<void, power::SleepRefusal> ask(
        core::Instant<core::ms> now) override;

    /// Moves the sleep on: the switch-off after the announce, the sleep
    /// once the supplies are cut, a new decision after a recheck.
    void tick(core::Instant<core::ms> now) override;

    /// Where the sleep is.
    [[nodiscard]] SleepPhase phase() const noexcept;

    /// The last refusal, until the next sleep is announced.
    [[nodiscard]] std::optional<power::SleepRefusal> lastRefusal()
        const noexcept;

    /// The last failure, until the next sleep is announced.
    [[nodiscard]] std::optional<SleepFailure> lastFailure() const noexcept;

private:
    /// Whether the port stopped what runs.
    enum class Prepared : std::uint8_t { No, Yes };

    /// Mutes and cuts the supplies once the announce has run.
    void quietDown(core::Instant<core::ms> now);

    /// Sleeps once the supplies are cut, or gives up after kSleepCutWait.
    void awaitCut(core::Instant<core::ms> now);

    /// Decides again on fresh facts once the latch of the battery is fresh.
    void recheck(core::Instant<core::ms> now);

    /// Decides on fresh facts, then sleeps or comes back.
    void sleepIfAllowed(core::Instant<core::ms> now);

    /// Restarts, or stays up to read the battery again, after a wake from
    /// a sleep planned with that supply.
    void afterWake(platform::WakeCause cause, power::ExternalPower supply);

    /// Undoes what the port stopped, and restarts if it cannot: the radio
    /// never stays up and unreachable. Keeps why for the next boot.
    void comeBack(power::SleepReturn why);

    SleepPorts ports_;
    SleepPhase phase_{SleepPhase::Awake};
    std::optional<core::Instant<core::ms>> since_;
    Prepared prepared_{Prepared::No};
    std::optional<power::SleepRefusal> lastRefusal_;
    std::optional<SleepFailure> lastFailure_;
};

}  // namespace composition
