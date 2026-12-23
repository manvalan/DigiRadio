// uses-cert: stamp-file GOLD 58D1-4B5D-87D2-853B
/// @file
/// Host tests of the cell port over the DSP task on fake hardware.

#include <gtest/gtest.h>

#include <thread>

#include "cell_test_constants.hpp"
#include "dsp_ports/cell_port_adapter.hpp"
#include "task_bench.hpp"
#include "task_thread.hpp"

using dsp::test::kDiagCell;
using dsp::test::kDiagWord;

/// The word lands in the cell and is read back.
// uses-cert: stamp GOLD 85C3-CF4B-5220-4A3C
TEST(CellPortAdapter, WritesTheCellAndReadsItBack)
{
    dsp::test::TaskBench bench;
    dsp_ports::CellPortAdapter port{bench.mailbox};
    const std::jthread runner(
        [&bench](const std::stop_token& stop) {
            dsp_ports::test::runTask(stop, bench.task);
        });
    ASSERT_TRUE(port.write(kDiagCell, kDiagWord));
    const auto held = port.read(kDiagCell);
    ASSERT_TRUE(held);
    EXPECT_EQ(held->value(), kDiagWord.value());
}

/// Without the analog supply nothing is written.
// uses-cert: stamp GOLD D730-9E6C-FAF0-B449
TEST(CellPortAdapter, RefusesWithoutSupply)
{
    dsp::test::TaskBench bench;
    bench.board.power.switchOff();
    dsp_ports::CellPortAdapter port{bench.mailbox};
    const std::jthread runner(
        [&bench](const std::stop_token& stop) {
            dsp_ports::test::runTask(stop, bench.task);
        });
    const auto done = port.write(kDiagCell, kDiagWord);
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), api::PortFailure::AnalogOff);
}
