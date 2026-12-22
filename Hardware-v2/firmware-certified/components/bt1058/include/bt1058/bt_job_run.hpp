// uses-cert: stamp-file GOLD 1292-DC03-DBEC-6D3C
/// @file
/// One order being carried out with the module, one AT line at a time.
#pragma once

#include <cstddef>
#include <optional>
#include <string_view>

#include "bt1058/bt_channel_constants.hpp"
#include "bt1058/bt_command_channel.hpp"
#include "bt1058/bt_event.hpp"
#include "bt1058/bt_speaker_types.hpp"
#include "core/point.hpp"

namespace bt1058 {

/// A line of an order, and how long its answer may take.
// uses-cert: stamp GOLD BD7E-9C53-FB98-9979
struct BtJobLine {
    /// The line, with its line end; it lives as long as the order.
    std::string_view text;
    /// Longest wait for OK or ERROR.
    core::Delay<core::ms> budget{kBtCommandTimeoutMs};
};

/// An order as the session drives it: it says the line to write, takes what
/// the module says and, at the end, tells how it went. No input or output.
/// An answer is taken only for a line this order wrote.
// uses-cert: stamp GOLD FAE3-119B-3CA1-685E
class IBtJobRun {
public:
    /// Lets the concrete order release its resources.
    virtual ~IBtJobRun() = default;

    /// The line to write now, when there is one.
    [[nodiscard]] virtual std::optional<BtJobLine> nextLine(
        core::Instant<core::ms> now) const = 0;

    /// Records that the line of nextLine() was written.
    virtual void markSent(core::Instant<core::ms> now) = 0;

    /// Takes a line of the module that is not OK or ERROR.
    virtual void onEvent(const BtEvent& event) = 0;

    /// Takes how the written line ended.
    virtual void onAnswer(BtAnswerOutcome outcome) = 0;

    /// Moves on to the time.
    virtual void tick(core::Instant<core::ms> now) = 0;

    /// Winds the order down: it ends as soon as the module is left quiet.
    virtual void stop() = 0;

    /// How it ended, once it has.
    [[nodiscard]] virtual std::optional<BtJobReport> report() const = 0;

    /// Lines of the module the order could not read, and dropped.
    // uses-cert: stamp GOLD F910-97A6-9ECA-5C8B
    [[nodiscard]] virtual std::size_t discarded() const { return 0; }
};

/// Keeps the first end of an order: a later one changes nothing.
void settleOnce(std::optional<BtJobReport>& kept, const BtJobReport& outcome);

}  // namespace bt1058
