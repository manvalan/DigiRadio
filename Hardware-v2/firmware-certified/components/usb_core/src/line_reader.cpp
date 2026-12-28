// uses-cert: stamp-file GOLD A308-DCBD-8118-81B7
/// @file
/// Lines and commands of the serial port.
#include "usb/line_reader.hpp"

#include <string_view>

namespace usb {

namespace {

/// The command a whole line spells; Unknown for any other text.
// uses-cert: stamp GOLD 0EDE-A130-7682-3011
LineCommand commandOf(std::string_view line) noexcept
{
    if (line == kHelloWord) {
        return LineCommand::Hello;
    }
    if (line == kDownloadWord) {
        return LineCommand::Download;
    }
    return LineCommand::Unknown;
}

}  // namespace

// uses-cert: stamp GOLD 2406-95EE-4A49-8334
void LineReader::push(char byte) noexcept
{
    ended_.reset();
    if (byte == kLineFeed || byte == kCarriageReturn) {
        endLine();
        return;
    }
    // A full reader drops the tail of the line: what it holds is longer
    // than any command, so the line is Unknown whatever the tail says.
    if (length_ < line_.size()) {
        line_[length_] = byte;
        ++length_;
    }
}

// uses-cert: stamp GOLD D1FF-AAD9-7E7C-B756
std::optional<LineCommand> LineReader::ended() const noexcept
{
    return ended_;
}

// uses-cert: stamp GOLD 96E1-BEE6-0502-66A1
void LineReader::endLine() noexcept
{
    const std::string_view line{line_.data(), length_};
    if (!line.empty()) {
        ended_ = commandOf(line);
    }
    length_ = 0;
}

}  // namespace usb
