// uses-cert: stamp-file GOLD C9AE-E415-8040-6267
/// @file
/// Tests of the line assembler and of the line reader of the BT1058.
#include <gtest/gtest.h>

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_event.hpp"
#include "bt1058/bt_line_assembler.hpp"
#include "bt_test_constants.hpp"

namespace {

using bt1058::BtEventKind;
using namespace std::string_view_literals;

/// Feeds the text as the bytes the UART gave.
// uses-cert: stamp GOLD C144-961F-A987-D7B8
void feedText(bt1058::BtLineAssembler& assembler, std::string_view text)
{
    const std::vector<std::uint8_t> bytes(text.begin(), text.end());
    assembler.feed(bytes);
}

/// Takes every waiting line out of the assembler.
// uses-cert: stamp GOLD BCE0-26FA-7607-BEF8
std::vector<std::string> drain(bt1058::BtLineAssembler& assembler)
{
    std::vector<std::string> lines;
    while (assembler.hasLine()) {
        assembler.next();
        lines.emplace_back(assembler.current());
    }
    return lines;
}

}  // namespace

/// A line split across two reads comes out whole, once.
// uses-cert: stamp GOLD 86DA-6E46-1483-AF95
TEST(BtLineAssemblerTest, JoinsALineSplitAcrossReads)
{
    bt1058::BtLineAssembler assembler;

    feedText(assembler, "+VER=FSC-BT");
    EXPECT_FALSE(assembler.hasLine());
    feedText(assembler, "1058\r\n");

    EXPECT_EQ(drain(assembler), std::vector<std::string>{"+VER=FSC-BT1058"});
}

/// Two lines in one read come out in order, and the empty line between the
/// CR and the LF is not a line.
// uses-cert: stamp GOLD 16CC-177C-BA72-7CEB
TEST(BtLineAssemblerTest, SeparatesTwoLinesOfOneRead)
{
    bt1058::BtLineAssembler assembler;

    feedText(assembler, "OK\r\n+DEVSTAT=1\r\n");

    EXPECT_EQ(drain(assembler),
              (std::vector<std::string>{"OK", "+DEVSTAT=1"}));
}

/// NUL bytes are noise and never part of a line.
// uses-cert: stamp GOLD 279D-EC9E-662A-2DC7
TEST(BtLineAssemblerTest, IgnoresNulBytes)
{
    bt1058::BtLineAssembler assembler;

    feedText(assembler, "O\0K\r\n"sv);

    EXPECT_EQ(drain(assembler), std::vector<std::string>{"OK"});
}

/// A line of the longest size is kept; one byte more drops the whole line,
/// counts it once, and the next line is intact.
// uses-cert: stamp GOLD 3662-E93F-9E20-68D9
TEST(BtLineAssemblerTest, DropsAnOverlongLineWhole)
{
    bt1058::BtLineAssembler assembler;
    const std::string longest(bt1058::kBtLineMaxBytes, 'x');

    feedText(assembler, longest + "\r\n");
    feedText(assembler, longest + "y\r\n");
    feedText(assembler, "OK\r\n");

    EXPECT_EQ(drain(assembler), (std::vector<std::string>{longest, "OK"}));
    EXPECT_EQ(assembler.dropped(), 1U);
}

/// When too many lines wait, the extra ones are dropped and counted, and the
/// first ones are not lost.
// uses-cert: stamp GOLD 8CDF-C54D-BEF4-243A
TEST(BtLineAssemblerTest, DropsLinesWhenTheQueueIsFull)
{
    bt1058::BtLineAssembler assembler;

    for (std::size_t index = 0; index <= bt1058::kBtPendingLinesMax;
         ++index) {
        feedText(assembler, "OK\r\n");
    }

    EXPECT_EQ(drain(assembler).size(), bt1058::kBtPendingLinesMax);
    EXPECT_EQ(assembler.dropped(), 1U);
}

/// next() with nothing waiting changes nothing.
// uses-cert: stamp GOLD C02D-DC72-00EA-0F62
TEST(BtLineAssemblerTest, NextWithNoLineKeepsTheCurrentOne)
{
    bt1058::BtLineAssembler assembler;
    feedText(assembler, "OK\r\n");
    assembler.next();

    assembler.next();

    EXPECT_EQ(assembler.current(), "OK");
}

/// OK and ERROR are told apart, with spaces around them trimmed.
// uses-cert: stamp GOLD 6DF7-C145-5504-AC42
TEST(BtEventTest, ReadsOkAndError)
{
    EXPECT_EQ(bt1058::parseBtLine("OK").kind, BtEventKind::Ok);
    EXPECT_EQ(bt1058::parseBtLine(" OK \r").kind, BtEventKind::Ok);
    EXPECT_EQ(bt1058::parseBtLine("ERROR").kind, BtEventKind::Error);
    EXPECT_EQ(bt1058::parseBtLine("ERROR:3").kind, BtEventKind::Error);
}

/// The version line is the banner and keeps its text.
// uses-cert: stamp GOLD BD22-4D20-9DD3-8D31
TEST(BtEventTest, ReadsTheBanner)
{
    const bt1058::BtEvent event =
        bt1058::parseBtLine("+VER=FSC-BT1058,V2.1.0,20260108");

    EXPECT_EQ(event.kind, BtEventKind::Banner);
    EXPECT_EQ(event.key, "VER");
    EXPECT_EQ(event.text, "FSC-BT1058,V2.1.0,20260108");
}

/// The numbered events carry their number.
// uses-cert: stamp GOLD 0096-77CD-5B19-1452
TEST(BtEventTest, ReadsTheNumberedEvents)
{
    const bt1058::BtEvent device = bt1058::parseBtLine("+DEVSTAT=1");
    const bt1058::BtEvent a2dp = bt1058::parseBtLine("+A2DPSTAT=4");
    const bt1058::BtEvent pair = bt1058::parseBtLine("+PAIR=0");

    EXPECT_EQ(device.kind, BtEventKind::DeviceStatus);
    EXPECT_EQ(device.number, 1U);
    EXPECT_EQ(a2dp.kind, BtEventKind::A2dpStatus);
    EXPECT_EQ(a2dp.number, bt1058_test::kStreamingState);
    EXPECT_EQ(pair.kind, BtEventKind::Pair);
    EXPECT_EQ(pair.number, 0U);
}

/// An A2DP state above the highest the manual lists, or one that is not a
/// number, is not trusted.
// uses-cert: stamp GOLD 9021-178D-2AF8-89F8
TEST(BtEventTest, RefusesAnA2dpStateOutOfRange)
{
    EXPECT_EQ(bt1058::parseBtLine("+A2DPSTAT=5").kind,
              BtEventKind::A2dpStatus);
    EXPECT_EQ(bt1058::parseBtLine("+A2DPSTAT=6").kind, BtEventKind::Unknown);
    EXPECT_EQ(bt1058::parseBtLine("+A2DPSTAT=x").kind, BtEventKind::Unknown);
    EXPECT_EQ(bt1058::parseBtLine("+DEVSTAT=").kind, BtEventKind::Unknown);
}

/// Other value lines keep their key and text, so the settings can be
/// compared.
// uses-cert: stamp GOLD 43FC-953B-2C81-85CF
TEST(BtEventTest, ReadsAValueLine)
{
    const bt1058::BtEvent event = bt1058::parseBtLine("+MODCFG=1");

    EXPECT_EQ(event.kind, BtEventKind::Value);
    EXPECT_EQ(event.key, "MODCFG");
    EXPECT_EQ(event.text, "1");
}

/// Lines that are not understood are Unknown, never an error of the module.
// uses-cert: stamp GOLD C9DC-517B-801B-A3DF
TEST(BtEventTest, UnknownLinesAreUnknown)
{
    EXPECT_EQ(bt1058::parseBtLine("").kind, BtEventKind::Unknown);
    EXPECT_EQ(bt1058::parseBtLine("hello").kind, BtEventKind::Unknown);
    EXPECT_EQ(bt1058::parseBtLine("+NOVALUE").kind, BtEventKind::Unknown);
    EXPECT_EQ(bt1058::parseBtLine("+=3").kind, BtEventKind::Unknown);
}

/// Spaces around the key and the value are not part of them, as the legacy
/// driver accepted "+SCAN =" and "+SCAN= END" from the module.
// uses-cert: stamp GOLD C2A9-25A8-D28D-A422
TEST(BtEventTest, IgnoresSpacesAroundTheEqualsSign)
{
    const bt1058::BtEvent a2dp = bt1058::parseBtLine("+A2DPSTAT = 3");
    const bt1058::BtEvent value = bt1058::parseBtLine("+MODCFG= 1 ");

    EXPECT_EQ(a2dp.kind, BtEventKind::A2dpStatus);
    EXPECT_EQ(a2dp.number, bt1058_test::kConnectedState);
    EXPECT_EQ(value.key, "MODCFG");
    EXPECT_EQ(value.text, "1");
}
