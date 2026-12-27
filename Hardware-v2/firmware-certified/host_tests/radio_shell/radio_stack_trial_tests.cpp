// uses-cert: stamp-file GOLD 6948-83C5-C174-3E4F
/// @file
/// Host tests of the trial image over the whole radio: after a boot of the
/// chip the stack sends the kept writes after the plan of the band, the
/// POWER_UP of the trial and the injection it chose.

#include <algorithm>
#include <functional>
#include <map>
#include <vector>

#include <gtest/gtest.h>

#include "../radio_core/boot_fakes.hpp"
#include "../radio_core/full_power_up_trial.hpp"
#include "../radio_core/trial_test_constants.hpp"
#include "radio/trial_boot.hpp"
#include "radio/trial_injection.hpp"
#include "radio/trial_overrides.hpp"
#include "radio_stack_rig.hpp"
#include "stack_test_constants.hpp"

namespace {

using radio_shell_test::RadioStackRig;

/// A DAB channel of the plan.
constexpr std::uint8_t kAnyChannel = 1;

/// Keeps the last bytes of every command on its way to the chip.
// uses-cert: stamp GOLD 4A14-1380-227F-481E
class CommandTap final : public platform::ISpiDevice {
public:
    /// The chip must outlive the tap.
    // uses-cert: stamp GOLD 2368-8EE4-219F-BD93
    explicit CommandTap(platform::ISpiDevice& chip) noexcept : chip_(chip)
    {
    }

    /// Keeps a command, then hands the frame to the chip.
    // uses-cert: stamp GOLD 79B6-6F27-3CB9-E7E6
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override
    {
        if (in.empty() && !out.empty()) {
            last_[out.front()].assign(out.begin(), out.end());
        }
        return chip_.transfer(out, in);
    }

    /// The last command with this opcode, empty when none was sent.
    // uses-cert: stamp GOLD 2529-B747-53A2-E815
    [[nodiscard]] const std::vector<std::uint8_t>& lastOf(std::uint8_t op)
    {
        return last_[op];
    }

private:
    platform::ISpiDevice& chip_;
    std::map<std::uint8_t, std::vector<std::uint8_t>> last_;
};

/// Keeps kWord at the free address for DAB.
// uses-cert: stamp GOLD E361-F04B-CB71-A986
void keepFreeWord(radio::TrialOverrides& writes)
{
    writes.adopt(radio::Band::Dab,
                 *radio::PropertyAddress::writable(trial_test::kFreeAddress),
                 radio::PropertyWord(trial_test::kWord));
}

/// Every part of the trial image, as the composition of a trial gives them.
// uses-cert: stamp GOLD EDE8-E4D8-EE76-F0A2
struct TrialImage {
    /// Property writes kept after the plan.
    radio::TrialOverrides writes;
    /// The wrap of POWER_UP.
    radio::TrialBoot boot;
    /// The injection of the DAB tunes.
    radio::TrialInjection injection;

    /// The ports the stack takes.
    // uses-cert: stamp GOLD F059-25E9-729D-CB02
    [[nodiscard]] radio_shell::RadioTrialPorts ports() noexcept
    {
        return {&writes, &boot, &injection};
    }

    /// Chooses the trial once the stack has wrapped the factory source.
    // uses-cert: stamp GOLD 1219-4250-A27B-96A2
    void choose()
    {
        injection.choose(radio::TuneInjection::High);
        if (radio::TrialPowerUp* trial = boot.trial()) {
            trial->adopt(radio_test::fullPowerUpTrial());
        }
    }
};

/// A DAB tune that boots the chip; built runs once the stack is built.
// uses-cert: stamp GOLD 9EFB-E2D6-BC56-3963
void tuneInDab(radio_test::Bench& bench,
               const radio_shell_test::RigRadio& radio,
               const std::function<void()>& built)
{
    bench.chip.script().image = radio_test::kRunsDab;
    // A refused tune ends the command before its STC wait, which the clock
    // of the rig, never moving, would not end.
    bench.chip.script().refused = radio_shell_test::kDabTuneFreqOp;
    RadioStackRig rig(radio);
    built();
    rig.powerOn();
    rig.stack.task().step();
    rig.system.signals.duringWait = [&] { rig.stack.task().step(); };
    static_cast<void>(rig.stack.tuner().tune(
        {.band = api::TunerBand::Dab, .freqIndex = kAnyChannel}));
}

/// SET_PROPERTY commands the chip took.
// uses-cert: stamp GOLD E600-2DFF-CC16-F670
std::ptrdiff_t setPropertiesOf(const radio_test::Bench& bench)
{
    return std::ranges::count(
        bench.journal, radio_test::Event{radio_test::Step::Command,
                                         radio_test::kSeenSetProperty});
}

/// SET_PROPERTY commands the chip took during a DAB tune that boots it,
/// with these writes kept by the trial.
// uses-cert: stamp GOLD 768C-7702-7776-1CBE
std::ptrdiff_t setPropertiesOfABoot(radio::IPropertyWrites& writes)
{
    radio_test::Bench bench;
    tuneInDab(bench, {&bench.chip, {&writes}}, [] {});
    return setPropertiesOf(bench);
}

}  // namespace

/// A write kept for DAB reaches the chip once more after its plan.
// uses-cert: stamp GOLD AB94-B3A2-CEE2-C44F
TEST(RadioStackTrial, SendsTheKeptWriteAfterThePlan)
{
    radio::TrialOverrides none;
    radio::TrialOverrides kept;
    keepFreeWord(kept);
    const std::ptrdiff_t plan = setPropertiesOfABoot(none);
    EXPECT_GT(plan, 0);
    EXPECT_EQ(setPropertiesOfABoot(kept), plan + 1);
}

/// With every port of the trial the boot sends the POWER_UP of the trial,
/// the kept write after the plan, and the tune the chosen injection.
// uses-cert: stamp GOLD 8536-8384-DB15-CA16
TEST(RadioStackTrial, EveryTrialPortReachesTheChip)
{
    radio::TrialOverrides none;
    radio_test::Bench bench;
    CommandTap tap(bench.chip);
    TrialImage image;
    keepFreeWord(image.writes);
    tuneInDab(bench, {&tap, image.ports()}, [&image] { image.choose(); });
    EXPECT_TRUE(std::ranges::equal(bench.chip.powerUpSent(),
                                   radio_test::kFullTrialPowerUpBytes));
    EXPECT_EQ(setPropertiesOf(bench), setPropertiesOfABoot(none) + 1);
    EXPECT_TRUE(std::ranges::equal(tap.lastOf(trial_test::kSetPropertyOp),
                                   trial_test::kSetFreeWordBytes));
    EXPECT_EQ(tap.lastOf(radio_shell_test::kDabTuneFreqOp)
                  .at(radio_shell_test::kArg1At),
              radio_shell_test::kHighSideArg1);
}
