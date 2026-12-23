// uses-cert: stamp-file GOLD 20D1-B00F-B913-57E7
/// @file
/// The one AT command of the BT1058 that is waiting for its answer.
#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

#include "bt1058/bt_channel_constants.hpp"
#include "bt1058/bt_event.hpp"
#include "core/point.hpp"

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
    /// The order being carried out: a search or a connection.
    Job,
};

/// A line to be written on the UART, and who its answer belongs to.
// uses-cert: stamp GOLD EC7E-D422-F380-7AE4
struct BtOutgoing {
    /// The line, with its line end.
    std::string_view line;
    /// Who writes it.
    BtCommandOwner owner;
    /// How long its answer may take.
    core::Delay<core::ms> budget{kBtCommandTimeoutMs};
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
/// here, on a monotonic instant. The caller
/// reads and consumes the answer after every onEvent() and tick(): a later
/// answer replaces one not consumed.
// uses-cert: stamp GOLD 69B9-DF79-2BA2-96B4
class BtCommandChannel {
public:
    /// Records that a line of the owner was just written, and how long its
    /// answer may take. With a command already in flight it is not
    /// recorded, and counts in rejected().
    void submit(BtCommandOwner owner, core::Instant<core::ms> now,
                core::Delay<core::ms> budget = core::Delay<core::ms>{
                    kBtCommandTimeoutMs}) noexcept;

    /// Ok and Error end the command in flight; with none in flight they
    /// count in unexpected(). Other lines end nothing.
    void onEvent(const BtEvent& event) noexcept;

    /// Ends the command in flight when its budget has passed.
    void tick(core::Instant<core::ms> now) noexcept;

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
    // uses-cert: stamp GOLD D341-CCF4-5104-237A
    struct InFlight {
        /// Who wrote it.
        BtCommandOwner owner;
        /// When it was written.
        core::Instant<core::ms> sent;
        /// How long its answer may take.
        core::Delay<core::ms> budget;
    };

    void finish(BtAnswerOutcome outcome) noexcept;

    std::optional<InFlight> inFlight_;
    std::optional<BtCommandAnswer> answer_;
    std::uint32_t rejected_ = 0;
    std::uint32_t unexpected_ = 0;
};

}  // namespace bt1058
