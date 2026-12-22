// uses-cert: stamp-file GOLD C6F5-3107-728F-1F40
/// @file
/// The one AT command of the BT1058 that is waiting for its answer.
#pragma once

#include <cstdint>
#include <optional>

#include "bt1058/bt_event.hpp"

namespace bt1058 {

/// Who wrote the command, and so who the answer belongs to.
enum class BtCommandOwner {
    /// The check that the module is alive.
    Ping,
    /// The reconciliation of the settings.
    Settings,
    /// The pairing window.
    Pairing,
    /// The request of audio.
    Audio,
    /// The periodic query of the A2DP state.
    Poll,
};

/// How a command ended.
enum class BtAnswerOutcome {
    /// The module said OK.
    Ok,
    /// The module said ERROR.
    Error,
    /// The module did not answer in time.
    TimedOut,
};

/// The end of one command.
// uses-cert: stamp GOLD 8D0F-5B79-F509-F11E
struct BtCommandAnswer {
    /// Who wrote the command.
    BtCommandOwner owner;
    /// How it ended.
    BtAnswerOutcome outcome;
};

/// Register of the single AT command in flight: the module does not say
/// which command an OK or ERROR answers, so only one may wait at a time.
/// It does no I/O: the caller writes the line on the UART and records it
/// here, on a monotonic time in 32-bit milliseconds, with wrap. The caller
/// reads and consumes the answer after every onEvent() and tick(): a later
/// answer replaces one not consumed.
// uses-cert: stamp GOLD 7244-2305-EEDE-C5FE
class BtCommandChannel {
public:
    /// Records that a line of the owner was just written. With a command
    /// already in flight it is not recorded, and counts in rejected().
    void submit(BtCommandOwner owner, std::uint32_t nowMs) noexcept;

    /// Ok and Error end the command in flight; with none in flight they
    /// count in unexpected(). Other lines end nothing.
    void onEvent(const BtEvent& event) noexcept;

    /// Ends the command in flight when kBtCommandTimeoutMs have passed.
    void tick(std::uint32_t nowMs) noexcept;

    /// The answer was taken: forgets it.
    void consumeAnswer() noexcept;

    /// The module was switched off or restarted: drops the command in
    /// flight and the answer. The counters stay.
    void reset() noexcept;

    /// The end of the last command, until consumed.
    [[nodiscard]] std::optional<BtCommandAnswer> answer() const noexcept;

    /// Whether no command is in flight.
    [[nodiscard]] bool isIdle() const noexcept;

    /// How many submit() found a command already in flight.
    [[nodiscard]] std::uint32_t rejected() const noexcept;

    /// How many OK or ERROR arrived with no command in flight.
    [[nodiscard]] std::uint32_t unexpected() const noexcept;

private:
    /// The command waiting for its answer.
    // uses-cert: stamp GOLD 8BE0-3516-F461-4D17
    struct InFlight {
        /// Who wrote it.
        BtCommandOwner owner;
        /// When it was written, in ms.
        std::uint32_t sentMs;
    };

    void finish(BtAnswerOutcome outcome) noexcept;

    std::optional<InFlight> inFlight_;
    std::optional<BtCommandAnswer> answer_;
    std::uint32_t rejected_ = 0;
    std::uint32_t unexpected_ = 0;
};

}  // namespace bt1058
