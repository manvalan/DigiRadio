// uses-cert: stamp-file GOLD 7BED-F581-CB48-B685
/// @file
/// Window in which the BT1058 is visible for pairing.
#pragma once

#include <cstdint>
#include <optional>

#include "bt1058/bt_at_line.hpp"

namespace bt1058 {

/// The pairing window: closed until a command opens it, and closed again by
/// command or after kBtPairWindowMs. It does no I/O: it says which line is
/// to be sent, on the time it is given (32-bit milliseconds, with wrap).
// uses-cert: stamp GOLD 89EA-A183-D243-7A0B
class BtPairingWindow {
public:
    /// Opens the window, or renews it: it lasts from this time on, and
    /// PairOn is to be sent.
    void open(std::uint32_t nowMs) noexcept;

    /// Closes an open window, and PairOff is to be sent. A closed one is
    /// left as it is.
    void close() noexcept;

    /// Closes the window when its time has passed.
    void tick(std::uint32_t nowMs) noexcept;

    /// The module lost its power or is being reset: closes the window with
    /// nothing to send.
    void forget() noexcept;

    /// Records that the pending line was written.
    void markSent() noexcept;

    /// Whether the module is to be visible.
    [[nodiscard]] bool isOpen() const noexcept;

    /// PairOn or PairOff still to be sent; empty when there is nothing.
    [[nodiscard]] std::optional<BtAtCommand> pending() const noexcept;

private:
    std::optional<std::uint32_t> openedMs_;
    std::optional<BtAtCommand> pending_;
};

}  // namespace bt1058
