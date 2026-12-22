// uses-cert: stamp-file GOLD 9DD6-EE0F-0EE7-48BA
/// @file
/// Tests of the incremental SigmaStudio+ frame parser.

#include <gtest/gtest.h>

#include <variant>
#include <vector>

#include "dsp/sigma_parser.hpp"
#include "sigma_frames.hpp"
#include "sigma_test_constants.hpp"

namespace dsp::test {
namespace {

/// Expects the request of kSigmaWriteFrame at the front.
// uses-cert: stamp GOLD 47D6-90FF-8C5B-8157
void expectLegacyWrite(const SigmaFrameParser& parser)
{
    const auto request = parser.next();
    ASSERT_TRUE(request.has_value());
    const auto& write = std::get<SigmaWrite>(*request);
    EXPECT_EQ(write.address, kSigmaDataAddress);
    EXPECT_EQ(write.mode, SigmaWriteMode::Block);
    EXPECT_EQ(write.data, frameOf(kSigmaPayload));
}

/// Expects the parser to have refused its input for good.
// uses-cert: stamp GOLD 9158-C362-A7E9-FF3F
void expectRefused(SigmaFrameParser& parser)
{
    EXPECT_EQ(parser.status().error(), DspError::BadArgument);
    EXPECT_FALSE(parser.next().has_value());
    EXPECT_FALSE(parser.feed(kSigmaReadFrame).has_value());
    EXPECT_FALSE(parser.next().has_value());
}

// uses-cert: stamp GOLD 972F-276E-F769-940F
TEST(SigmaFrameParser, ReadsAWriteInOneChunk)
{
    SigmaFrameParser parser;
    EXPECT_TRUE(parser.feed(kSigmaWriteFrame).has_value());
    expectLegacyWrite(parser);
    parser.drop();
    EXPECT_FALSE(parser.next().has_value());
}

// uses-cert: stamp GOLD 6D6C-6023-582C-2436
TEST(SigmaFrameParser, ReadsAWriteByteByByte)
{
    SigmaFrameParser parser;
    for (const std::uint8_t byte : kSigmaWriteFrame) {
        EXPECT_FALSE(parser.next().has_value());
        EXPECT_TRUE(parser.feed({&byte, 1}).has_value());
    }
    expectLegacyWrite(parser);
}

// uses-cert: stamp GOLD 3F8D-5D91-D4BC-697C
TEST(SigmaFrameParser, WaitsForTheRestOfASplitFrame)
{
    SigmaFrameParser parser;
    const std::span bytes{kSigmaWriteFrame};
    EXPECT_TRUE(parser.feed(bytes.first(kSigmaSplitAt)).has_value());
    EXPECT_FALSE(parser.next().has_value());
    parser.drop();
    EXPECT_TRUE(parser.feed(bytes.subspan(kSigmaSplitAt)).has_value());
    expectLegacyWrite(parser);
}

// uses-cert: stamp GOLD 9CC7-0357-EA19-A02A
TEST(SigmaFrameParser, YieldsTwoFramesOfOneChunkInOrder)
{
    SigmaFrameParser parser;
    Frame chunk = frameOf(kSigmaWriteFrame);
    chunk.insert(chunk.end(), kSigmaReadFrame.begin(), kSigmaReadFrame.end());
    EXPECT_TRUE(parser.feed(chunk).has_value());
    expectLegacyWrite(parser);
    parser.drop();
    const auto read = std::get<SigmaRead>(parser.next().value());
    EXPECT_EQ(read.address, kSigmaDataAddress);
    EXPECT_EQ(read.length, kSigmaOneWord);
}

// uses-cert: stamp GOLD 0542-5C68-77EC-3A90
TEST(SigmaFrameParser, TellsASafeloadWrite)
{
    SigmaFrameParser parser;
    EXPECT_TRUE(parser.feed(safeloadFrame(kSigmaDataAddress, kSigmaOneWord)));
    const auto write = std::get<SigmaWrite>(parser.next().value());
    EXPECT_EQ(write.mode, SigmaWriteMode::Safeload);
}

// uses-cert: stamp GOLD A05F-3A24-3710-6FB5
TEST(SigmaFrameParser, RefusesAnUnknownCommandAtItsFirstByte)
{
    SigmaFrameParser parser;
    const std::uint8_t command = kSigmaUnknownCommand;
    EXPECT_FALSE(parser.feed({&command, 1}).has_value());
    expectRefused(parser);
}

// uses-cert: stamp GOLD 3F7A-9D93-441F-763C
TEST(SigmaFrameParser, RefusesABadFrameBehindAGoodOne)
{
    SigmaFrameParser parser;
    Frame chunk = frameOf(kSigmaWriteFrame);
    chunk.push_back(kSigmaUnknownCommand);
    EXPECT_TRUE(parser.feed(chunk).has_value());
    expectLegacyWrite(parser);
    parser.drop();
    expectRefused(parser);
}

// uses-cert: stamp GOLD FD4A-C362-307D-2D82
TEST(SigmaFrameParser, RefusesATotalThatDisagreesWithTheDataLength)
{
    SigmaFrameParser parser;
    Frame frame = frameOf(kSigmaWriteFrame);
    ++frame[kSigmaWriteTotalAt];
    EXPECT_FALSE(parser.feed(frame).has_value());
    expectRefused(parser);
}

// uses-cert: stamp GOLD 055C-3068-846C-341B
TEST(SigmaFrameParser, RefusesAnOversizeWriteFromItsHeader)
{
    SigmaFrameParser parser;
    const Frame frame = writeFrame(kSigmaDataAddress, kSigmaOversize);
    const std::span header = std::span{frame}.first(kSigmaHeaderSize);
    EXPECT_FALSE(parser.feed(header).has_value());
    expectRefused(parser);
}

// uses-cert: stamp GOLD 1C1D-95B2-1D60-E3DE
TEST(SigmaFrameParser, RefusesOversizeAndEmptyReads)
{
    SigmaFrameParser parser;
    EXPECT_FALSE(parser.feed(readFrame(kSigmaDataAddress, kSigmaOversize)));
    expectRefused(parser);
    parser.reset();
    EXPECT_FALSE(parser.feed(readFrame(kSigmaDataAddress, 0)));
}

// uses-cert: stamp GOLD BF1D-A3DA-38D9-CC04
TEST(SigmaFrameParser, TakesTheLargestMessage)
{
    SigmaFrameParser parser;
    EXPECT_TRUE(parser.feed(writeFrame(kSigmaDm1Address, kSigmaLargest)));
    const auto write = std::get<SigmaWrite>(parser.next().value());
    EXPECT_EQ(write.data.size(), kSigmaLargest);
    parser.reset();
    EXPECT_TRUE(parser.feed(readFrame(kSigmaDm1Address, kSigmaLargest)));
}

// uses-cert: stamp GOLD 6FE5-A719-36D0-C3BD
TEST(SigmaFrameParser, IgnoresTheTotalOfAReadRequest)
{
    SigmaFrameParser parser;
    Frame frame = frameOf(kSigmaReadFrame);
    frame[kSigmaReadTotalAt] = 1;
    EXPECT_TRUE(parser.feed(frame).has_value());
    EXPECT_TRUE(parser.next().has_value());
}

// uses-cert: stamp GOLD 3920-F4D6-CB81-05EA
TEST(SigmaFrameParser, BoundsWhatItHolds)
{
    SigmaFrameParser parser;
    Frame flood;
    while (flood.size() < kSigmaFlood) {
        flood.insert(
            flood.end(), kSigmaReadFrame.begin(), kSigmaReadFrame.end());
    }
    EXPECT_FALSE(parser.feed(flood).has_value());
    expectRefused(parser);
}

// uses-cert: stamp GOLD 38C0-C0B0-D677-A913
TEST(SigmaFrameParser, AcceptsInputAgainAfterReset)
{
    SigmaFrameParser parser;
    const std::uint8_t command = kSigmaUnknownCommand;
    EXPECT_FALSE(parser.feed({&command, 1}).has_value());
    parser.reset();
    EXPECT_TRUE(parser.status().has_value());
    EXPECT_TRUE(parser.feed(kSigmaWriteFrame).has_value());
    expectLegacyWrite(parser);
}

}  // namespace
}  // namespace dsp::test
