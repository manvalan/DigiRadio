// uses-cert: stamp-file GOLD 9FF6-7551-DF8A-E481
/// @file
/// Window in which the BT1058 is visible for pairing.
#pragma once

#include <cstdint>
#include <optional>

#include "bt1058/bt_at_line.hpp"
#include "bt1058/bt_command_channel.hpp"
#include "core/point.hpp"

namespace bt1058 {

/// Where the pairing window is, as far as the module has confirmed it.
enum class BtPairingState : std::uint8_t {
    /// Not visible.
    Closed,
    /// PairOn is to be answered.
    Opening,
    /// The module said OK to PairOn.
    Open,
    /// PairOff is to be answered: the module may still be visible.
    Closing,
};

/// Whether the module still lets the window be closed.
enum class PairingHealth : std::uint8_t {
    /// Nothing against it.
    Ok,
    /// PairOff failed kBtPairAttempts times: only a reset closes it.
    Stuck,
};

/// The pairing window, confirmed by the module: Closed until a command opens
/// it, then Opening until OK to PairOn, Open until a command closes it or
/// kBtPairWindowMs have passed, Closing until OK to PairOff. It does no I/O:
/// it says which line is to be sent, on the instant it is given.
// uses-cert: stamp GOLD 1C66-B120-BE49-5AB6
class BtPairingWindow {
public:
    /// Asks for the window, or renews it: it lasts from this time on. An
    /// open window stays open with nothing to send.
    void open(core::Instant<core::ms> now) noexcept;

    /// Starts closing a window that is opening or open. Otherwise nothing.
    void close() noexcept;

    /// Once after forget(), or from the start: a closed window starts
    /// closing, so that the module is known not to be visible.
    void closeAtStart() noexcept;

    /// Closes the window when its time has passed.
    void tick(core::Instant<core::ms> now) noexcept;

    /// The module lost its power or is being reset: Closed, with nothing to
    /// send.
    void forget() noexcept;

    /// Records that the pending line was written.
    void markSent() noexcept;

    /// Takes how the written line ended. OK confirms the state asked for;
    /// ERROR to PairOn closes; other failures leave the line to be sent
    /// again. The answer of a line the window no longer wants is dropped.
    void onAnswer(BtAnswerOutcome outcome) noexcept;

    /// Where the window is.
    [[nodiscard]] BtPairingState state() const noexcept;

    /// Stuck when PairOff cannot be confirmed.
    [[nodiscard]] PairingHealth health() const noexcept;

    /// PairOn or PairOff to be written now; empty while one is awaited, when
    /// there is nothing to say and when the window is stuck.
    [[nodiscard]] std::optional<BtAtCommand> pending() const noexcept;

private:
    /// What became of the line of the present state.
    enum class Line : std::uint8_t {
        /// To be written.
        Due,
        /// Written, its answer is awaited.
        Sent,
        /// Written for a state left meanwhile: its answer means nothing.
        Stale,
    };

    /// Whether the closing of the start is still to be done.
    enum class Start : std::uint8_t { Owed, Done };

    void enter(BtPairingState state) noexcept;
    void takeAnswer(BtAnswerOutcome outcome) noexcept;

    BtPairingState state_ = BtPairingState::Closed;
    Line line_ = Line::Due;
    Start start_ = Start::Owed;
    std::uint32_t failures_ = 0;
    core::Instant<core::ms> opened_{core::Delay<core::ms>{0}};
};

}  // namespace bt1058
