// uses-cert: stamp-file GOLD 1507-C4B0-77CE-6ED1
/// @file
/// Cuts the bytes of the BT1058 UART into lines, with a bound on memory.
#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <span>
#include <string>
#include <string_view>

namespace bt1058 {

/// Collects bytes and hands out complete lines, one at a time. A line ends at
/// CR or LF; empty lines and NUL bytes are ignored. A line longer than
/// kBtLineMaxBytes is dropped whole and counted. At most kBtPendingLinesMax
/// lines wait: the next ones are dropped and counted.
// uses-cert: stamp GOLD CE04-8787-6C4E-C918
class BtLineAssembler {
public:
    /// Adds the bytes the UART gave.
    void feed(std::span<const std::uint8_t> bytes);

    /// True when a complete line is waiting.
    [[nodiscard]] bool hasLine() const noexcept;

    /// Makes the oldest waiting line the current one. Does nothing when none
    /// is waiting.
    void next();

    /// The line made current by the last next(), without its line end.
    [[nodiscard]] std::string_view current() const noexcept;

    /// Lines dropped so far, for being too long or for lack of room.
    [[nodiscard]] std::size_t dropped() const noexcept;

private:
    void addByte(std::uint8_t byte);
    void endLine();

    std::string partial_;
    std::deque<std::string> ready_;
    std::string current_;
    std::size_t dropped_ = 0;
    bool discarding_ = false;
};

}  // namespace bt1058
