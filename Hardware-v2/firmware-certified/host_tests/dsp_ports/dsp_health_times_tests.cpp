// uses-cert: stamp-file GOLD 706D-4CBD-4302-5B9A
/// @file
/// A command carried out by the DSP task shows its time in the "dsp" member
/// of the health card.

#include <gtest/gtest.h>

#include <cstddef>
#include <string>

#include "../section_text.hpp"
#include "dsp_ports/dsp_health_section.hpp"
#include "timed_bench.hpp"

namespace dsp_ports {
namespace {

// uses-cert: stamp GOLD 0126-FBF0-3054-68D0
TEST(DspHealthTimes, ShowsTheTimeACommandTookTheTask)
{
    dsp::test::TimedBench bench;
    DspHealthSection section;
    section.bind(bench.snapshot);

    const std::size_t writes = bench.ticked(dsp::Mute{});

    ASSERT_GT(writes, 0U);
    const auto text = boot_test::textOf(section.renderValue()).value_or("");
    const auto entry = R"("sw":)" + std::to_string(writes) + ",";
    EXPECT_NE(text.find(entry), std::string::npos) << text;
}

}  // namespace
}  // namespace dsp_ports
