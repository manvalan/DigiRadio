// uses-cert: stamp-file GOLD 6859-305B-5EE0-67B7
/// @file
/// The ordered switch-off: mute, a short wait on the tick, then the
/// analog off command. Nothing here blocks the wait.
#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <optional>

#include "commands/command_dispatcher.hpp"
#include "compose/standby_ledger.hpp"
#include "core/periodic.hpp"
#include "power/i_analog_control.hpp"
#include "power/listening_types.hpp"

namespace composition {

/// How many times a person has asked to listen.
enum class PlayCount : std::uint32_t {};

/// A switch-off asked of the sequence.
// uses-cert: stamp GOLD 87C5-9679-9A73-64D2
struct OffRequest {
    /// Person, Sleep or Idle.
    power::OffCause cause;
    /// Where the person asked from, also for Sleep; not read for Idle.
    commands::Channel channel;
    /// The plays seen when idleness was judged: a later play voids it.
    PlayCount seen{};
};

/// What the sequence acts through. All of it outlives the sequence.
// uses-cert: stamp GOLD 5702-F7FE-92C0-AFFE
struct QuietPorts {
    /// The standby every actor uses: it mutes through the output gate.
    compose::StandbyLedger& output;
    /// Makes the tokens of the off commands.
    const commands::CommandDispatcher& dispatcher;
    /// The analog domain.
    power::IAnalogControl& control;
};

/// Idle, or muting until kQuietSettle has passed. Any task may call it.
// uses-cert: stamp GOLD 56F7-8F60-5D07-5713
class QuietSequence final : public core::IPeriodic {
public:
    /// Takes the ports; touches nothing.
    explicit QuietSequence(const QuietPorts& ports) noexcept;

    /// Mutes and notes the instant; a failed mute does not stop the off.
    /// While muting, a person takes over an idle request, not the reverse.
    void begin(const OffRequest& request, core::Instant<core::ms> now);

    /// Once kQuietSettle has passed, sends the off command of the request.
    void tick(core::Instant<core::ms> now) override;

    /// A person asked to listen: a switch-off under way is dropped and the
    /// output reopens.
    void playAsked();

    /// Records a switch-off made by someone else.
    void note(power::OffCause cause) noexcept;

    /// True between begin and the off command.
    [[nodiscard]] bool stopping() const;

    /// Why the radio was last switched off.
    [[nodiscard]] power::OffCause lastOff() const noexcept;

    /// The plays so far.
    [[nodiscard]] PlayCount plays() const noexcept;

private:
    /// A request muting since an instant.
    // uses-cert: stamp GOLD FEC3-4013-881F-A821
    struct Muting {
        OffRequest request;
        core::Instant<core::ms> since;
    };

    /// Who holds the output shut.
    enum class Hold : std::uint8_t { None, Ours };

    /// Takes the standby unless someone already holds it.
    void silence();

    /// Sends the off command and records the cause.
    void cut(const OffRequest& request, core::Instant<core::ms> now);

    QuietPorts ports_;
    std::optional<Muting> muting_;
    Hold hold_{Hold::None};
    std::atomic<power::OffCause> lastOff_{power::OffCause::None};
    std::atomic<PlayCount> plays_{};
    mutable std::mutex mutex_;
};

}  // namespace composition
