// uses-cert: stamp-file GOLD C06A-6312-2936-2076
/// @file
/// The ordered switch-off: mute, a short wait on the tick, then the
/// analog off command. Nothing here blocks the wait.
#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <optional>
#include <type_traits>

#include "commands/command_dispatcher.hpp"
#include "compose/standby_ledger.hpp"
#include "core/periodic.hpp"
#include "power/i_analog_control.hpp"
#include "power/listening_types.hpp"
#include "svc/sound_hold_port.hpp"

namespace composition {

/// How many times a person has asked to listen.
enum class PlayCount : std::uint32_t {};

/// How many switch-offs have been given a cause; it wraps around.
enum class OffCount : std::uint16_t {};

/// The last cause and its number, read and written as one.
// uses-cert: stamp GOLD 1115-AD77-85CC-3807
struct OffNote {
    power::OffCause cause;
    /// Always zero: keeps the representation free of padding for the
    /// compare-exchange, which compares bytes.
    std::uint8_t noPadding{0};
    OffCount count;
};

static_assert(std::has_unique_object_representations_v<OffNote>,
              "the compare-exchange must not see padding bytes");

static_assert(std::atomic<OffNote>::is_always_lock_free,
              "a cause and its count must not need a lock");

/// A switch-off asked of the sequence.
// uses-cert: stamp GOLD EC05-4F32-8F91-4B14
struct OffRequest {
    /// Person, Sleep or Idle.
    power::OffCause cause;
    /// Where the person asked from, also for Sleep; not read for Idle.
    commands::Channel channel;
    /// The plays seen when idleness was judged: a later play voids it.
    PlayCount seen{};
};

/// What the sequence acts through. All of it outlives the sequence.
// uses-cert: stamp GOLD AF28-1E0C-5C90-2FF0
struct QuietPorts {
    /// The standby every actor uses: it mutes through the output gate.
    compose::StandbyLedger& output;
    /// Makes the tokens of the off commands.
    const commands::CommandDispatcher& dispatcher;
    /// The analog domain.
    power::IAnalogControl& control;
    /// Holds the sound from the mute to the cut.
    svc::ISoundHold& stopping;
    /// Holds the sound while the standby is taken, until the user wakes it.
    svc::ISoundHold& standbyHold;
};

/// Idle, or muting until kQuietSettle has passed. Any task may call it.
// uses-cert: stamp GOLD B565-9A3B-B280-D8A3
class QuietSequence final : public core::IPeriodic {
public:
    /// Takes the ports; touches nothing.
    explicit QuietSequence(const QuietPorts& ports) noexcept;

    /// Holds the sound, mutes and notes the instant; a failed mute does not
    /// stop the off.
    /// While muting, a person takes over an idle request, not the reverse.
    void begin(const OffRequest& request, core::Instant<core::ms> now);

    /// Once kQuietSettle has passed, sends the off command of the request.
    /// The hold of the standby stays, also when the supplies did not drop,
    /// until a person asks to listen or a command powers the domain again.
    void tick(core::Instant<core::ms> now) override;

    /// A person asked to listen: a switch-off under way is dropped, both
    /// holds are released and then the output reopens.
    void playAsked();

    /// Records a switch-off made by someone else.
    void note(power::OffCause cause) noexcept;

    /// True between begin and the off command.
    [[nodiscard]] bool stopping() const;

    /// Why the radio was last switched off.
    [[nodiscard]] power::OffCause lastOff() const noexcept;

    /// The causes noted so far: a change says someone named a switch-off.
    [[nodiscard]] OffCount offs() const noexcept;

    /// The plays so far.
    [[nodiscard]] PlayCount plays() const noexcept;

private:
    /// A request muting since an instant.
    // uses-cert: stamp GOLD 64D3-D1C6-C80C-3384
    struct Muting {
        OffRequest request;
        core::Instant<core::ms> since;
    };

    /// Who holds the output shut.
    enum class Hold : std::uint8_t { None, Ours };

    /// Holds the sound, then takes the standby unless someone holds it.
    void silence();

    /// Releases the hold of a standby that ended with its supplies: the
    /// domain was seen off and a command has powered it again.
    void followSupply(core::Instant<core::ms> now);

    /// Sends the off command and records the cause.
    void cut(const OffRequest& request, core::Instant<core::ms> now);

    QuietPorts ports_;
    std::optional<Muting> muting_;
    Hold hold_{Hold::None};
    std::atomic<OffNote> lastOff_{OffNote{power::OffCause::None, {}, {}}};
    std::atomic<PlayCount> plays_{};
    bool seenOff_{false};
    mutable std::mutex mutex_;
};

}  // namespace composition
