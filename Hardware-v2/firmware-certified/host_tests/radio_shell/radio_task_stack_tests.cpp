// uses-cert: stamp-file GOLD D12B-D6F4-23C3-993F
/// @file
/// The stack the radio task needs for a full DAB scan that reads a full
/// ensemble: the path of the panic of 27/12 (v0.14.1, board 1).
///
/// A death test, because an overflow is what is tested: the real task code
/// steps the scan on a thread of kHostRadioStack bytes over a guard page,
/// and a deeper path dies of SIGSEGV on the guard, as the board's task
/// died on its stack guard. The thread's stack is painted first, so a path
/// that fits must also leave kStackMargin free; the child prints what it
/// measured. Why the host size is not the board's: stack_test_constants.hpp.

#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>

#include <gtest/gtest.h>

#include "dab_task_rig.hpp"
#include "painted_stack.hpp"

namespace {

using radio_shell_test::DabTaskRig;
using radio_shell_test::kHostRadioStack;
using radio_shell_test::kStackMargin;

/// Steps the scan to its end on the painted stack; whether it ran there.
// uses-cert: stamp GOLD 4A6B-1C15-B42E-69DF
bool sweepOn(radio_shell_test::PaintedStack& stack, DabTaskRig& rig)
{
    std::function<void()> sweep = [&rig] {
        for (std::size_t turn = 0;
             turn < radio_test::kMostTurns && rig.scanning(); ++turn) {
            rig.task.step();
        }
    };
    return stack.host(sweep);
}

/// The child of the death test: scans on the small stack, then ends the
/// process with success only when the scan ended and the margin is free.
// uses-cert: stamp GOLD 7092-89E3-70D4-B718
[[noreturn]] void scanOnTheTaskStack()
{
    const auto rig = std::make_unique<DabTaskRig>();
    const bool started = rig->call(
        radio::command::StartScan{radio_shell_test::kFullDabScan});
    radio_shell_test::PaintedStack stack{kHostRadioStack};
    const bool ran = started && sweepOn(stack, *rig) && !rig->scanning();
    const std::size_t free = stack.untouched();
    std::fprintf(stderr, "radio task stack: %zu of %zu B free\n", free,
                 kHostRadioStack);
    std::_Exit(ran && free >= kStackMargin ? EXIT_SUCCESS : EXIT_FAILURE);
}

// uses-cert: stamp GOLD 56CA-6B10-E688-7872
TEST(RadioTaskStackDeathTest, AFullDabScanFitsTheTaskWithItsMargin)
{
    if (radio_shell_test::kSanitizedFrames) {
        GTEST_SKIP() << "the stack budget is for the plain host build";
    }
    GTEST_FLAG_SET(death_test_style, "threadsafe");
    EXPECT_EXIT(scanOnTheTaskStack(), testing::ExitedWithCode(EXIT_SUCCESS),
                "free");
}

}  // namespace
