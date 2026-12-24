// uses-cert: stamp-file GOLD A1A5-742E-B2E9-D017
/// @file
/// Host tests of the DSP service with a core that starts late.

#include <gtest/gtest.h>

#include "core_status_test_constants.hpp"
#include "service_bench.hpp"

/// A core that starts 3 ms after the download is waited for: Running.
// uses-cert: stamp GOLD 8435-1F67-948F-E7C0
TEST(DspServiceStart, RunsWithACoreThatStartsLate)
{
    dsp::test::Bench bench;
    bench.board.bus.serveCoreInTurn(dsp::test::kCoreThreeMsLate);
    bench.step();
    EXPECT_EQ(bench.service.state(), dsp::DspState::Running);
    EXPECT_FALSE(bench.service.lastError());
}
