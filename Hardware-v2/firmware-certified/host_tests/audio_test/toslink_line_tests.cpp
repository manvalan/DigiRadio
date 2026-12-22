// uses-cert: stamp-file GOLD 4338-AD24-DC9D-186C
/// @file
/// L5: the S/PDIF transmitter, as its registers tell it.

#include <gtest/gtest.h>

#include "atest/lines.hpp"
#include "fake_board.hpp"

namespace {

using namespace atest;
using atest::fakes::Board;

// uses-cert: stamp GOLD E9A8-C249-0498-E628
TEST(ToslinkLineTest, PassesAsProgrammedWithNoLevels)
{
    Board board;
    const LineResult result = runToslinkLine(board.ports);
    ASSERT_TRUE(std::holds_alternative<LinePass>(result));
    EXPECT_FALSE(std::get<LinePass>(result).seen);
}

// uses-cert: stamp GOLD F9AF-2317-8EA9-D93F
TEST(ToslinkLineTest, FailsWhenARegisterDiffers)
{
    Board board;
    board.dsp.script.spdif = dsp::SpdifState::Different;
    EXPECT_EQ(std::get<LineFail>(runToslinkLine(board.ports)).why,
        FailReason::RegisterMismatch);
}

// uses-cert: stamp GOLD D3A6-04A3-27FF-D840
TEST(ToslinkLineTest, FailsWhenTheChipCannotBeRead)
{
    Board board;
    board.dsp.script.measureError = dsp::ProbeError::Dsp;
    EXPECT_EQ(std::get<LineFail>(runToslinkLine(board.ports)).why,
        FailReason::DspError);
}

}  // namespace
