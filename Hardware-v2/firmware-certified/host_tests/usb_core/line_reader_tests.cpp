// uses-cert: stamp-file GOLD 7A3B-306C-381B-D7D7
/// @file
/// Host tests of the reader of the command lines of the serial port.

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "usb/line_reader.hpp"
#include "usb/usb_constants.hpp"
#include "usb_test_constants.hpp"

using usb::LineCommand;

namespace {

/// The commands the reader gives for the bytes, in order.
// uses-cert: stamp GOLD C9F9-D145-C156-7C2B
std::vector<LineCommand> commandsOf(usb::LineReader& reader,
                                    std::string_view bytes)
{
    std::vector<LineCommand> commands;
    for (const char byte : bytes) {
        reader.push(byte);
        const std::optional<LineCommand> command = reader.ended();
        if (command.has_value()) {
            commands.push_back(*command);
        }
    }
    return commands;
}

/// A line longer than the reader holds, that ends with a command.
// uses-cert: stamp GOLD B9AD-3913-7409-DF93
std::string overlongLine(std::string_view command)
{
    return std::string(usb::kMaxLineBytes, usb_test::kJunkByte) +
           std::string(command) + "\n";
}

}  // namespace

/// The two commands, each on a line of its own.
// uses-cert: stamp GOLD 0630-A1DD-2CCB-F79C
TEST(LineReader, ReadsTheCommands)
{
    usb::LineReader reader;
    EXPECT_EQ(commandsOf(reader, "hello\n"),
              std::vector<LineCommand>{LineCommand::Hello});
    EXPECT_EQ(commandsOf(reader, "download\n"),
              std::vector<LineCommand>{LineCommand::Download});
}

/// A terminal ends a line with CR, CRLF or LF: one command each, and the
/// empty line between CR and LF is no command.
// uses-cert: stamp GOLD D073-7A19-1861-F042
TEST(LineReader, TakesEveryLineEnd)
{
    usb::LineReader reader;
    EXPECT_EQ(commandsOf(reader, "hello\r"),
              std::vector<LineCommand>{LineCommand::Hello});
    EXPECT_EQ(commandsOf(reader, "hello\r\nhello\n"),
              (std::vector<LineCommand>{LineCommand::Hello,
                                        LineCommand::Hello}));
}

/// A command comes only with the end of its line.
// uses-cert: stamp GOLD D73F-E794-A6B9-F1A5
TEST(LineReader, WaitsForTheEndOfTheLine)
{
    usb::LineReader reader;
    EXPECT_TRUE(commandsOf(reader, "download").empty());
    EXPECT_EQ(commandsOf(reader, "\n"),
              std::vector<LineCommand>{LineCommand::Download});
}

/// Empty lines and bytes with no line end give nothing.
// uses-cert: stamp GOLD C6D5-FA0F-D00F-EC3E
TEST(LineReader, EmptyLinesAreNoCommand)
{
    usb::LineReader reader;
    EXPECT_TRUE(commandsOf(reader, "\n\r\n\r").empty());
    EXPECT_TRUE(commandsOf(reader, usb_test::kArrowUp).empty());
}

/// Anything else, even close to a command, is Unknown.
// uses-cert: stamp GOLD 2065-5069-60E9-B1F2
TEST(LineReader, OtherLinesAreUnknown)
{
    usb::LineReader reader;
    EXPECT_EQ(commandsOf(reader, "Download\n"),
              std::vector<LineCommand>{LineCommand::Unknown});
    EXPECT_EQ(commandsOf(reader, " download\n"),
              std::vector<LineCommand>{LineCommand::Unknown});
    EXPECT_EQ(commandsOf(reader, "downloadx\n"),
              std::vector<LineCommand>{LineCommand::Unknown});
    EXPECT_EQ(commandsOf(reader, "hell\n"),
              std::vector<LineCommand>{LineCommand::Unknown});
}

/// A line longer than the limit is Unknown, even when it ends with a
/// command: its tail is never read as a line of its own.
// uses-cert: stamp GOLD F5BB-738D-3907-E2FD
TEST(LineReader, OverlongLineIsUnknown)
{
    usb::LineReader reader;
    EXPECT_EQ(commandsOf(reader, overlongLine("download")),
              std::vector<LineCommand>{LineCommand::Unknown});
}

/// After an overlong line the reader starts again from empty.
// uses-cert: stamp GOLD 8F80-899F-6339-DFFE
TEST(LineReader, StartsAgainAfterAnOverlongLine)
{
    usb::LineReader reader;
    EXPECT_EQ(commandsOf(reader, overlongLine("hello") + "download\n"),
              (std::vector<LineCommand>{LineCommand::Unknown,
                                        LineCommand::Download}));
}

/// A line that fills the reader exactly is still read whole.
// uses-cert: stamp GOLD 8380-BFA8-4DD3-5D1F
TEST(LineReader, ReadsALineAsLongAsTheLimit)
{
    usb::LineReader reader;
    const std::string full(usb::kMaxLineBytes, usb_test::kJunkByte);
    EXPECT_EQ(commandsOf(reader, full + "\nhello\n"),
              (std::vector<LineCommand>{LineCommand::Unknown,
                                        LineCommand::Hello}));
}
