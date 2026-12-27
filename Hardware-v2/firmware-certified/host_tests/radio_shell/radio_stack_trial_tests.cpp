// uses-cert: stamp-file GOLD D718-78E4-AF5C-9081
/// @file
/// Host tests of the trial image over the whole radio: after a boot of the
/// chip the stack sends the kept writes after the plan of the band.

#include <algorithm>

#include <gtest/gtest.h>

#include "../radio_core/boot_fakes.hpp"
#include "../radio_core/trial_test_constants.hpp"
#include "radio/trial_overrides.hpp"
#include "radio_stack_rig.hpp"
#include "stack_test_constants.hpp"

namespace {

using radio_shell_test::RadioStackRig;

/// A DAB channel of the plan.
constexpr std::uint8_t kAnyChannel = 1;

/// SET_PROPERTY commands the chip took during a DAB tune that boots it,
/// with these writes kept by the trial.
// uses-cert: stamp GOLD 52C8-5F4A-2724-6C07
std::ptrdiff_t setPropertiesOfABoot(radio::IPropertyWrites& writes)
{
    radio_test::Bench bench;
    bench.chip.script().image = radio_test::kRunsDab;
    // A refused tune ends the command before its STC wait, which the clock
    // of the rig, never moving, would not end.
    bench.chip.script().refused = radio_shell_test::kDabTuneFreqOp;
    RadioStackRig rig(radio_shell_test::RigRadio{&bench.chip, {&writes}});
    rig.powerOn();
    rig.stack.task().step();
    rig.system.signals.duringWait = [&] { rig.stack.task().step(); };
    static_cast<void>(rig.stack.tuner().tune(
        {.band = api::TunerBand::Dab, .freqIndex = kAnyChannel}));
    return std::ranges::count(
        bench.journal, radio_test::Event{radio_test::Step::Command,
                                         radio_test::kSeenSetProperty});
}

}  // namespace

/// A write kept for DAB reaches the chip once more after its plan.
// uses-cert: stamp GOLD 6968-BC7F-B834-1CAA
TEST(RadioStackTrial, SendsTheKeptWriteAfterThePlan)
{
    radio::TrialOverrides none;
    radio::TrialOverrides kept;
    kept.adopt(radio::Band::Dab,
               *radio::PropertyAddress::writable(trial_test::kFreeAddress),
               radio::PropertyWord(trial_test::kWord));
    const std::ptrdiff_t plan = setPropertiesOfABoot(none);
    EXPECT_GT(plan, 0);
    EXPECT_EQ(setPropertiesOfABoot(kept), plan + 1);
}
