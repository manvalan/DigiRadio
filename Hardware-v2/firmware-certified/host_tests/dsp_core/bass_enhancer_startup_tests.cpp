// uses-cert: stamp-file GOLD B115-3C93-0C88-C969
/// @file
/// Host tests that no start-up writes the bass enhancer switch: the value of
/// the program stays until the bass enhancer command changes it.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "dsp_test_constants.hpp"
#include "safeload_log.hpp"
#include "sent_cells.hpp"
#include "service_bench.hpp"
#include "sound_test_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::test::Buffer;
using dsp::test::TaskBench;

/// Every word written into the switch cell, by block or through the data
/// slots of a safeload, is the one the program image carries, once for each
/// download.
// uses-cert: stamp GOLD 33F3-E27E-A3FB-437B
void expectOnlyTheImageWroteTheSwitch(TaskBench& bench, std::size_t downloads)
{
    const Buffer shipped{dsp::test::kEnhancerSwitchShippedBytes.begin(),
                         dsp::test::kEnhancerSwitchShippedBytes.end()};
    const std::vector<Buffer> images(downloads, shipped);
    EXPECT_EQ(dsp::test::sentToCell(bench.board.bus.writes(),
                                    dsp::test::kEnhancerSwitchCell),
              images);
    EXPECT_TRUE(dsp::test::wordsOf(bench.board.bus,
                                   dsp::test::kEnhancerSwitchCell)
                    .empty());
}

}  // namespace

/// The download, its setup and the restore of source and volume leave the
/// switch to the program, after a power cycle too.
// uses-cert: stamp GOLD E856-A389-1BBA-8355
TEST(BassEnhancerStartup, NoStartUpWritesTheSwitch)
{
    TaskBench bench;
    ASSERT_TRUE(bench.served(dsp::SetSourceIndex{}));
    ASSERT_TRUE(bench.served(dsp::SetVolumeDb{}));
    ASSERT_TRUE(bench.served(dsp::Unmute{}));
    expectOnlyTheImageWroteTheSwitch(bench, 1);
    bench.board.power.switchOff();
    bench.step();
    bench.board.power.switchOn();
    bench.task.tick();
    ASSERT_EQ(bench.service.state(), dsp::DspState::Running);
    expectOnlyTheImageWroteTheSwitch(bench, 2);
}

/// Only the bass enhancer command writes it.
// uses-cert: stamp GOLD 6F3F-6EC7-4A57-9B70
TEST(BassEnhancerStartup, TheCommandWritesTheSwitch)
{
    TaskBench bench;
    ASSERT_TRUE(bench.served(dsp::SetBassEnhancer{
        dsp::BassEnhancerMode::Off,
        dsp::BassIntensity::make(dsp::test::kIntensityDouble).value()}));
    const std::vector<std::int32_t> bypassed{0};
    EXPECT_EQ(dsp::test::wordsOf(bench.board.bus,
                                 dsp::test::kEnhancerSwitchCell),
              bypassed);
}
