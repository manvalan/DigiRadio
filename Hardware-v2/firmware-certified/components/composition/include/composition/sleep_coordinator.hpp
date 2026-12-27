// uses-cert: stamp-file GOLD D3B5-8E5C-A0AA-B02E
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
#include "power/i_sleep_facts.hpp"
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
// uses-cert: stamp GOLD C4D8-4D88-90BF-EC16
struct SleepPorts {
    /// The facts of the decision.
    const power::ISleepFacts& facts;
    /// The ordered switch-off, the only one there is.
    QuietSequence& quiet;
    /// The analog domain, read only.
    const power::IAnalogControl& analog;
    /// The light sleep of the chip.
    platform::ISleepPort& port;
};

/// Owns the sleep from the long press to the wake. The services loop runs
/// it, and the button asks it from the same task.
// uses-cert: stamp GOLD D34E-82B3-090C-ED5A
class SleepCoordinator final : public core::IPeriodic {
public:
    /// Takes the ports; touches nothing.
    explicit SleepCoordinator(const SleepPorts& ports) noexcept;

    /// The long press: announces the sleep, or says why not. Nothing is
    /// switched off yet.
    [[nodiscard]] std::expected<void, power::SleepRefusal> ask(
        core::Instant<core::ms> now);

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

    SleepPorts ports_;
    SleepPhase phase_{SleepPhase::Awake};
    std::optional<core::Instant<core::ms>> since_;
    Prepared prepared_{Prepared::No};
    power::ExternalPower supply_{power::ExternalPower::Unknown};
    std::optional<power::SleepRefusal> lastRefusal_;
    std::optional<SleepFailure> lastFailure_;
};

}  // namespace composition
