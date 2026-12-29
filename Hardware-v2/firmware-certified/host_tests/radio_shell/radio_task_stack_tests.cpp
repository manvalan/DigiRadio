// uses-cert: stamp-file GOLD 125A-D2B2-9763-DF85
/// @file
/// The stack the radio task needs for the DAB paths that read a full
/// ensemble: the full DAB scan, the path of the panic of 27/12 (v0.14.1,
/// board 1), and the play of a service by the following desk.
///
/// Death tests, because an overflow is what is tested: the real code runs
/// on a thread of kHostRadioStack bytes over a guard page, and a deeper
/// path dies of SIGSEGV on the guard, as the board's task died on its stack
/// guard. The thread's stack is painted first, and a path that fits must
/// also stay under a ceiling set just above what it measures today, so
/// that one ServiceList copied by value again is enough to fail; the child
/// prints what it used. Why the sizes are what they are:
/// stack_test_constants.hpp.

#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>

#include <gtest/gtest.h>

#include "dab_task_rig.hpp"
#include "follow_rig.hpp"
#include "painted_stack.hpp"

namespace {

using radio_shell_test::DabTaskRig;
using radio_shell_test::kHostRadioStack;
using radio_shell_test::PaintedStack;

/// Ends the child of a death test whose work did not run to its end.
// uses-cert: stamp GOLD 6F51-39E1-8B5D-F832
[[noreturn]] void endUnfinished()
{
    std::fputs("radio task stack: the work did not end\n", stderr);
    std::_Exit(EXIT_FAILURE);
}

/// Ends the child of a death test whose work ran to its end: with success
/// only when it used no more of the stack than the ceiling.
// uses-cert: stamp GOLD 1E6A-BBA4-5D8D-AFC4
[[noreturn]] void endWithin(const PaintedStack& stack, std::size_t ceiling)
{
    const std::size_t used = stack.used();
    std::fprintf(stderr, "radio task stack: %zu B used, ceiling %zu B\n",
                 used, ceiling);
    std::_Exit(used <= ceiling ? EXIT_SUCCESS : EXIT_FAILURE);
}

/// Steps the scan to its end on the painted stack; whether it ran there.
// uses-cert: stamp GOLD 373B-37E5-FFF7-9933
bool sweepOn(PaintedStack& stack, DabTaskRig& rig)
{
    std::function<void()> sweep = [&rig] {
        for (std::size_t turn = 0;
             turn < radio_test::kMostTurns && rig.scanning(); ++turn) {
            rig.task.step();
        }
    };
    return stack.host(sweep);
}

/// The child of the boot test: the first turn of the scan, the boot of DAB,
/// runs on the stack, under a ceiling of its own.
// uses-cert: stamp GOLD 4C6E-1370-3BC0-99A8
[[noreturn]] void bootOnTheTaskStack()
{
    const auto rig = std::make_unique<DabTaskRig>();
    const bool started = rig->call(
        radio::command::StartScan{radio_shell_test::kFullDabScan});
    std::function<void()> boot = [&rig] { rig->task.step(); };
    PaintedStack stack{kHostRadioStack};
    const bool ran = started && stack.host(boot) && rig->scanning();
    if (!ran) {
        endUnfinished();
    }
    endWithin(stack, radio_shell_test::kScanBootStackCeiling);
}

/// The child of the scan test: the real radio task scans on the stack.
/// Its first turn, the boot of DAB, runs before: the ceiling is that of
/// the sweep, and the boot has its own test (bootOnTheTaskStack).
// uses-cert: stamp GOLD 4D70-D0D0-F7C9-ABCF
[[noreturn]] void scanOnTheTaskStack()
{
    const auto rig = std::make_unique<DabTaskRig>();
    const bool started = rig->call(
        radio::command::StartScan{radio_shell_test::kFullDabScan});
    rig->task.step();
    PaintedStack stack{kHostRadioStack};
    const bool ran = started && sweepOn(stack, *rig) && !rig->scanning();
    if (!ran) {
        endUnfinished();
    }
    endWithin(stack, radio_shell_test::kScanStackCeiling);
}

/// The following desk over one full ensemble on radio_test::kFirstChannel.
// uses-cert: stamp GOLD 02A3-0C46-7559-0DA2
struct DabPlayRig {
    /// Puts the ensemble on the air of the chip.
    // uses-cert: stamp GOLD CD67-A63C-9FD0-DCCC
    DabPlayRig()
    {
        chip.dab.air(radio_test::kFirstChannel,
                     {.services = radio_test::kFullServices});
    }

    /// Tunes the ensemble and loads its list, as the hunt of the DAB
    /// following does before it plays; whether both succeeded.
    // uses-cert: stamp GOLD F263-45EA-A737-79B6
    [[nodiscard]] bool tuneAndLoad()
    {
        const auto channel =
            *radio::DabChannel::fromIndex(radio_test::kFirstChannel);
        return chip.desk.startDab(channel) && chip.desk.pollDab() &&
               chip.desk.loadServices();
    }

    /// Plays the last service of the list; whether it plays.
    // uses-cert: stamp GOLD 78E2-1FDE-7793-D54F
    [[nodiscard]] bool playLast()
    {
        return chip.desk
            .play(radio::DabServiceId{radio_shell_test::kFirstEnsembleLastId})
            .has_value();
    }

    radio_test::FollowRig chip;
};

/// The child of the play test: the list is loaded on the main thread, so
/// that the stack measures the play alone, then the desk plays on it.
// uses-cert: stamp GOLD E0FE-EA30-F1C7-FD01
[[noreturn]] void playOnTheTaskStack()
{
    const auto rig = std::make_unique<DabPlayRig>();
    bool played = false;
    std::function<void()> play = [&rig, &played] {
        played = rig->playLast();
    };
    PaintedStack stack{kHostRadioStack};
    const bool ran = rig->tuneAndLoad() && stack.host(play);
    if (!ran || !played) {
        endUnfinished();
    }
    endWithin(stack, radio_shell_test::kPlayStackCeiling);
}

/// The stack budget holds for the plain host build only: a sanitizer grows
/// every frame (TSan: the sweep leaves 3.6 KB of the 16).
// uses-cert: stamp GOLD DDB2-065B-FE8F-DC54
class RadioTaskStackDeathTest : public testing::Test {
protected:
    /// Skips under a sanitizer; a death test child runs alone.
    // uses-cert: stamp GOLD 04D6-98CB-FA5A-5CED
    void SetUp() override
    {
        if (radio_shell_test::kSanitizedFrames) {
            GTEST_SKIP() << "the stack budget is for the plain host build";
        }
        GTEST_FLAG_SET(death_test_style, "threadsafe");
    }
};

// uses-cert: stamp GOLD 4F63-9053-249D-DA1D
TEST_F(RadioTaskStackDeathTest, TheBootOfAScanStaysUnderItsCeiling)
{
    EXPECT_EXIT(bootOnTheTaskStack(), testing::ExitedWithCode(EXIT_SUCCESS),
                "used");
}

// uses-cert: stamp GOLD 1FD4-4B6A-4450-6543
TEST_F(RadioTaskStackDeathTest, AFullDabScanStaysUnderItsCeiling)
{
    EXPECT_EXIT(scanOnTheTaskStack(), testing::ExitedWithCode(EXIT_SUCCESS),
                "used");
}

// uses-cert: stamp GOLD AB8C-7319-C3C0-5A27
TEST_F(RadioTaskStackDeathTest, PlayingAServiceStaysUnderItsCeiling)
{
    EXPECT_EXIT(playOnTheTaskStack(), testing::ExitedWithCode(EXIT_SUCCESS),
                "used");
}

}  // namespace
