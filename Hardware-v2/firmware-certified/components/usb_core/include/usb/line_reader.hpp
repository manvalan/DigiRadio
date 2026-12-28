// uses-cert: stamp-file GOLD 6B9A-23C4-9FDC-5A9D
/// @file
/// The command lines of the serial port.
#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include "usb/usb_constants.hpp"
#include "usb/usb_types.hpp"

namespace usb {

/// Gathers the bytes of the serial port into lines and reads each line as
/// a command. A line ends with LF or CR; an empty line is no command. A
/// line longer than kMaxLineBytes is Unknown as a whole: its tail is
/// dropped up to the end of the line, and the bytes kept are longer than
/// any command. Then the reader starts empty.
// uses-cert: stamp GOLD 7C50-E106-FC85-B8D6
class LineReader {
public:
    /// Takes one byte of the port.
    void push(char byte) noexcept;

    /// The command of the line the last byte ended; nothing when it ended
    /// none, or an empty one.
    [[nodiscard]] std::optional<LineCommand> ended() const noexcept;

private:
    /// Reads the line gathered and empties the reader.
    void endLine() noexcept;

    std::array<char, kMaxLineBytes> line_{};
    std::size_t length_ = 0;
    std::optional<LineCommand> ended_;
};

}  // namespace usb
