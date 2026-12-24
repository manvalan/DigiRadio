// uses-cert: stamp-file GOLD E78C-5B84-C726-D727
/// @file
/// Host tests of the whole radio over fakes of the board.

#include <gtest/gtest.h>

#include <memory>

#include "../boot_shell/fake_timing_apis.hpp"
#include "../radio_core/xtal_record_values.hpp"
#include "radio_stack_rig.hpp"

namespace {

using platform_test::FakeGpioPin;
using radio_shell_test::RadioStackRig;

/// A DAB channel of the plan.
constexpr std::uint8_t kAnyChannel = 1;

/// The instant of the boot.
constexpr core::Instant<core::ms> kBoot{core::Delay<core::ms>{0}};

}  // namespace

/// With the analog side off a turn of the task uses no line and no bus.
// uses-cert: stamp GOLD 4D52-0714-0850-303C
TEST(RadioStack, AnalogOffTouchesNothing)
{
    RadioStackRig rig;
    rig.stack.task().step();
    EXPECT_TRUE(rig.board.rstb.calls().empty());
    EXPECT_TRUE(rig.board.smode.calls().empty());
    EXPECT_TRUE(rig.board.spi.host.calls.empty());
    EXPECT_TRUE(rig.board.spi.host.frames.empty());
    EXPECT_EQ(rig.stack.health().health().analog, radio::AnalogSupply::Off);
}

/// The reading ports answer from what the radio left, sending nothing.
// uses-cert: stamp GOLD A575-B47C-1AD1-9637
TEST(RadioStack, ServesSignalAndSlidesWithNothingHeard)
{
    const RadioStackRig rig;
    const auto& readers = rig.stack.readers();
    EXPECT_EQ(readers.signal.quality().error(), api::PortFailure::AnalogOff);
    EXPECT_EQ(readers.slides.current().error(), api::PortFailure::NotFound);
    EXPECT_TRUE(rig.board.spi.host.frames.empty());
}

/// Before anything is heard the RDS and its time are empty.
// uses-cert: stamp GOLD F9DD-DA67-41D8-87AE
TEST(RadioStack, PublishesNoRdsAtStart)
{
    const RadioStackRig rig;
    EXPECT_FALSE(rig.stack.programme().snapshot().name.has_value());
    EXPECT_EQ(rig.stack.programme().reception().read, 0);
    EXPECT_FALSE(rig.stack.fmTime().latestTime().has_value());
}

/// Powered by a person, a boot selects SPI, opens the bus and drives the
/// chip; a mute chip is left in reset.
// uses-cert: stamp GOLD DD69-DC68-296F-4922
TEST(RadioStack, BootsThroughTheGatedLines)
{
    RadioStackRig rig;
    rig.powerOn();
    // The first turn is the refresh; the next one serves the tune.
    rig.stack.task().step();
    rig.system.signals.duringWait = [&] { rig.stack.task().step(); };
    const auto tuned = rig.stack.tuner().tune(
        {.band = api::TunerBand::Dab, .freqIndex = kAnyChannel});
    EXPECT_FALSE(tuned.has_value());
    EXPECT_EQ(rig.board.smode.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(rig.board.rstb.outputLevel(), radio::kRstbAsserted);
    EXPECT_EQ(rig.board.spi.host.count("init"), 1);
    EXPECT_FALSE(rig.board.spi.host.frames.empty());
}

/// The task is supervised before it exists.
// uses-cert: stamp GOLD EA75-442B-B0F7-FF6D
TEST(RadioStack, StartRegistersTheHeartbeatAndCreatesTheTask)
{
    RadioStackRig rig;
    ASSERT_TRUE(rig.stack.start().has_value());
    ASSERT_TRUE(rig.system.tasks.started().has_value());
    EXPECT_EQ(rig.system.tasks.started()->stackWords,
              radio_shell::kRadioTaskStackBytes);
    EXPECT_TRUE(
        rig.system.monitor.beat(radio_shell::kRadioTaskId, kBoot).has_value());
}

/// A task the system refuses is reported.
// uses-cert: stamp GOLD 0C3F-84CC-3AB7-BFAD
TEST(RadioStack, StartReportsARefusedTask)
{
    RadioStackRig rig;
    rig.system.tasks.failWith(boot_shell::kEspOk + 1);
    EXPECT_FALSE(rig.stack.start().has_value());
}

/// A heartbeat slot already taken is reported, and no task is made.
// uses-cert: stamp GOLD C7FC-8674-DBC2-69D7
TEST(RadioStack, StartNeedsItsHeartbeatSlot)
{
    RadioStackRig rig;
    auto& monitor = rig.system.monitor;
    ASSERT_TRUE(
        monitor.registerTask(radio_shell::kRadioTaskId, kBoot).has_value());
    EXPECT_FALSE(rig.stack.start().has_value());
    EXPECT_FALSE(rig.system.tasks.started().has_value());
}

/// The entry the system runs loops while asked to, then parks.
// uses-cert: stamp GOLD 962D-5E6D-256D-8C69
TEST(RadioStack, TheTaskEntryParksWhenTheLoopEnds)
{
    RadioStackRig rig;
    ASSERT_TRUE(rig.stack.start().has_value());
    rig.system.run.running = false;
    const auto spec = *rig.system.tasks.started();
    spec.entry(spec.context);
    EXPECT_TRUE(rig.system.tasks.suspended());
}

/// The stack resolves the crystal from the records it is given.
// uses-cert: stamp GOLD F4DC-934B-2F36-189B
TEST(RadioStack, StartsFromTheLegacyRecordItIsGiven)
{
    RadioStackRig rig;
    rig.legacy.held = radio::RecordRead::valid(radio_test::kRecordParams);
    const auto stack = std::make_unique<radio_shell::RadioStack>(
        rig.boardSeams(), rig.systemSeams());
    const auto crystal = stack->health().health().crystal;
    ASSERT_TRUE(crystal.has_value());
    EXPECT_EQ(crystal->origin, radio::CrystalOrigin::Eeprom);
    EXPECT_EQ(crystal->params, radio_test::kRecordParams);
}

/// The following port stores through the seam of the board.
// uses-cert: stamp GOLD E6C4-2452-C6A9-C0CE
TEST(RadioStack, ServesFollowingFromItsStore)
{
    RadioStackRig rig;
    rig.powerOn();

    ASSERT_TRUE(
        rig.stack.following().apply({api::AfFollow::Enabled, {}}));

    ASSERT_TRUE(rig.settings.following.kept.has_value());
    EXPECT_EQ(rig.settings.following.kept->follow, radio::AfFollow::Enabled);
    EXPECT_TRUE(rig.board.spi.host.frames.empty());
}

/// The stack starts on the internal copy, chosen by priority.
// uses-cert: stamp GOLD 936F-8BF3-A60A-87F0
TEST(RadioStack, StartsOnTheInternalCopyOfTheImages)
{
    const RadioStackRig rig;
    const auto images = rig.stack.health().health().images;
    ASSERT_TRUE(images.has_value());
    EXPECT_EQ(images->source, radio::SourceChoice::internal(
                                  radio::FallbackReason::Priority));
}

/// Before a boot the copy is chosen again, and still not read on U3.
// uses-cert: stamp GOLD C6BC-3430-A7C7-AE86
TEST(RadioStack, ChoosesTheCopyAgainBeforeABoot)
{
    RadioStackRig rig;
    rig.board.u3.why.reset();
    rig.board.u3.file.erase();
    rig.powerOn();
    rig.stack.task().step();
    rig.system.signals.duringWait = [&] { rig.stack.task().step(); };
    static_cast<void>(rig.stack.tuner().tune(
        {.band = api::TunerBand::Dab, .freqIndex = kAnyChannel}));
    const auto images = rig.stack.health().health().images;
    ASSERT_TRUE(images.has_value());
    EXPECT_EQ(images->source, radio::SourceChoice::internal(
                                  radio::FallbackReason::Priority));
    EXPECT_FALSE(rig.board.spi.host.frames.empty());
}
