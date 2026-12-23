// uses-cert: stamp-file GOLD D113-EE7F-BB34-7C7C
/// @file
/// Host tests of the DSP service with a core that starts late.

#include <gtest/gtest.h>

#include "core_status_test_constants.hpp"
#include "service_bench.hpp"

/// A core that starts 3 ms after the download is waited for: Running.
// uses-cert: stamp GOLD 3CD1-CB7F-C34D-4030
TEST(DspServiceStart, RunsWithACoreThatStartsLate)
{
    dsp::test::Bench bench;
    bench.board.bus.serveCoreInTurn(dsp::test::kCoreThreeMsLate);
    bench.step();
    EXPECT_EQ(bench.service.state(), dsp::DspState::Running);
    EXPECT_FALSE(bench.service.lastError());
}
