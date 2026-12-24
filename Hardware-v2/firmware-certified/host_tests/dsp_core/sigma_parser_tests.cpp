// uses-cert: stamp-file GOLD DF92-2730-9529-309C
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
// uses-cert: stamp GOLD 9B3F-4C21-520C-F458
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
// uses-cert: stamp GOLD 38D9-E04F-070C-8D1C
void expectRefused(SigmaFrameParser& parser)
{
    EXPECT_EQ(parser.status().error(), DspError::BadArgument);
    EXPECT_FALSE(parser.next().has_value());
    EXPECT_FALSE(parser.feed(kSigmaReadFrame).has_value());
    EXPECT_FALSE(parser.next().has_value());
}

// uses-cert: stamp GOLD E729-C8B7-0004-3161
TEST(SigmaFrameParser, ReadsAWriteInOneChunk)
{
    SigmaFrameParser parser;
    EXPECT_TRUE(parser.feed(kSigmaWriteFrame).has_value());
    expectLegacyWrite(parser);
    parser.drop();
    EXPECT_FALSE(parser.next().has_value());
}

// uses-cert: stamp GOLD 85D2-377B-E4B9-8138
TEST(SigmaFrameParser, ReadsAWriteByteByByte)
{
    SigmaFrameParser parser;
    for (const std::uint8_t byte : kSigmaWriteFrame) {
        EXPECT_FALSE(parser.next().has_value());
        EXPECT_TRUE(parser.feed({&byte, 1}).has_value());
    }
    expectLegacyWrite(parser);
}

// uses-cert: stamp GOLD CA85-FAAF-21E5-F76F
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

// uses-cert: stamp GOLD 267C-221D-1B35-A120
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

// uses-cert: stamp GOLD D90D-A4B2-76BD-2B59
TEST(SigmaFrameParser, TellsASafeloadWrite)
{
    SigmaFrameParser parser;
    EXPECT_TRUE(parser.feed(safeloadFrame(kSigmaDataAddress, kSigmaOneWord)));
    const auto write = std::get<SigmaWrite>(parser.next().value());
    EXPECT_EQ(write.mode, SigmaWriteMode::Safeload);
}

// uses-cert: stamp GOLD 4ECF-735D-5A05-F0B1
TEST(SigmaFrameParser, RefusesAnUnknownCommandAtItsFirstByte)
{
    SigmaFrameParser parser;
    const std::uint8_t command = kSigmaUnknownCommand;
    EXPECT_FALSE(parser.feed({&command, 1}).has_value());
    expectRefused(parser);
}

// uses-cert: stamp GOLD 9DDC-FE93-71A5-7131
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

// uses-cert: stamp GOLD CCC4-C26A-4C4A-ED16
TEST(SigmaFrameParser, RefusesATotalThatDisagreesWithTheDataLength)
{
    SigmaFrameParser parser;
    Frame frame = frameOf(kSigmaWriteFrame);
    ++frame[kSigmaWriteTotalAt];
    EXPECT_FALSE(parser.feed(frame).has_value());
    expectRefused(parser);
}

// uses-cert: stamp GOLD C2AB-6F69-36DD-D3BD
TEST(SigmaFrameParser, RefusesAnOversizeWriteFromItsHeader)
{
    SigmaFrameParser parser;
    const Frame frame = writeFrame(kSigmaDataAddress, kSigmaOversize);
    const std::span header = std::span{frame}.first(kSigmaHeaderSize);
    EXPECT_FALSE(parser.feed(header).has_value());
    expectRefused(parser);
}

// uses-cert: stamp GOLD EE4C-B215-1CED-3D33
TEST(SigmaFrameParser, RefusesOversizeAndEmptyReads)
{
    SigmaFrameParser parser;
    EXPECT_FALSE(parser.feed(readFrame(kSigmaDataAddress, kSigmaOversize)));
    expectRefused(parser);
    parser.reset();
    EXPECT_FALSE(parser.feed(readFrame(kSigmaDataAddress, 0)));
}

// uses-cert: stamp GOLD 49C2-F769-7E12-0D82
TEST(SigmaFrameParser, TakesTheLargestMessage)
{
    SigmaFrameParser parser;
    EXPECT_TRUE(parser.feed(writeFrame(kSigmaDm1Address, kSigmaLargest)));
    const auto write = std::get<SigmaWrite>(parser.next().value());
    EXPECT_EQ(write.data.size(), kSigmaLargest);
    parser.reset();
    EXPECT_TRUE(parser.feed(readFrame(kSigmaDm1Address, kSigmaLargest)));
}

// uses-cert: stamp GOLD 4D45-0454-66EB-ABDC
TEST(SigmaFrameParser, IgnoresTheTotalOfAReadRequest)
{
    SigmaFrameParser parser;
    Frame frame = frameOf(kSigmaReadFrame);
    frame[kSigmaReadTotalAt] = 1;
    EXPECT_TRUE(parser.feed(frame).has_value());
    EXPECT_TRUE(parser.next().has_value());
}

// uses-cert: stamp GOLD 672A-F594-5F19-A03A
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

// uses-cert: stamp GOLD 5AE1-D2B7-FC05-6F11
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
