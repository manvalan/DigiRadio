// uses-cert: stamp-file GOLD 7529-339C-60EA-ECC4
/// @file
/// Host tests of the whole radio over fakes of the board.

#include <gtest/gtest.h>

#include <memory>

#include "../boot_shell/fake_timing_apis.hpp"
#include "../radio_core/scan_test_constants.hpp"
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
// uses-cert: stamp GOLD 6287-BBB7-0AD9-DFA6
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
// uses-cert: stamp GOLD A1E8-A88D-683B-879C
TEST(RadioStack, ServesSignalAndSlidesWithNothingHeard)
{
    const RadioStackRig rig;
    const auto& readers = rig.stack.readers();
    EXPECT_EQ(readers.signal.quality().error(), api::PortFailure::AnalogOff);
    EXPECT_EQ(readers.slides.current().error(), api::PortFailure::NotFound);
    EXPECT_TRUE(rig.board.spi.host.frames.empty());
}

/// The curve port reads the scan data and the record of the board: idle,
/// with the line saved there in use, and it starts nothing analog off.
// uses-cert: stamp GOLD 19F0-7EE4-21BD-533E
TEST(RadioStack, ServesTheCurveOverTheRecordOfTheBoard)
{
    RadioStackRig rig;
    ASSERT_TRUE(rig.settings.dabLine.save(radio::VaractorLine::factory()));
    api::IAntennaCurve& curve = rig.stack.sweeps().curve;

    const auto view = curve.snapshot();

    ASSERT_TRUE(view.has_value());
    EXPECT_EQ(view->state, api::CurveJobState::Idle);
    EXPECT_EQ(view->inUse.origin, api::VaractorOriginView::Nvs);
    EXPECT_EQ(curve.start({}).error(), api::JobFailure::AnalogOff);
    ASSERT_TRUE(curve.factory().has_value());
    EXPECT_FALSE(rig.settings.dabLine.held.line.has_value());
    EXPECT_TRUE(rig.board.spi.host.frames.empty());
}

/// The crystal job port reads the scan data and the values the stack
/// resolved from the records: idle, with the EEPROM record in use, and it
/// starts nothing with the analog side off.
// uses-cert: stamp GOLD E7AC-9484-B20F-A760
TEST(RadioStack, ServesTheCrystalJobOverTheValuesInUse)
{
    RadioStackRig rig;
    rig.legacy.held = radio::RecordRead::valid(radio_test::kRecordParams);
    const auto stack = std::make_unique<radio_shell::RadioStack>(
        rig.boardSeams(), rig.systemSeams());
    api::ICrystalJob& job = stack->sweeps().crystal;

    const auto view = job.snapshot();

    ASSERT_TRUE(view.has_value());
    EXPECT_EQ(view->state, api::CrystalJobState::Idle);
    EXPECT_EQ(view->inUse.origin, api::CrystalOriginView::Eeprom);
    EXPECT_EQ(view->inUse.values.trim.value().value(),
              radio_test::kRecordParams.trim.value());
    EXPECT_EQ(job.start({.station = core::Frequency<core::kHz>{
                             radio_test::kLowStationKhz}})
                  .error(),
              api::JobFailure::AnalogOff);
    EXPECT_TRUE(rig.board.spi.host.frames.empty());
}

/// Before anything is heard the RDS and its time are empty.
// uses-cert: stamp GOLD F2FB-107C-2072-975F
TEST(RadioStack, PublishesNoRdsAtStart)
{
    const RadioStackRig rig;
    EXPECT_FALSE(rig.stack.programme().snapshot().name.has_value());
    EXPECT_EQ(rig.stack.programme().reception().read, 0);
    EXPECT_FALSE(rig.stack.fmTime().latestTime().has_value());
}

/// Powered by a person, a boot selects SPI, opens the bus and drives the
/// chip; a mute chip is left in reset.
// uses-cert: stamp GOLD EBA3-1EC0-1A2F-22EB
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
// uses-cert: stamp GOLD 1975-DB08-32A0-5B9E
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
// uses-cert: stamp GOLD 06EE-718B-0A9C-7A4B
TEST(RadioStack, StartReportsARefusedTask)
{
    RadioStackRig rig;
    rig.system.tasks.failWith(boot_shell::kEspOk + 1);
    EXPECT_FALSE(rig.stack.start().has_value());
}

/// A heartbeat slot already taken is reported, and no task is made.
// uses-cert: stamp GOLD 52C2-3BC3-C233-4231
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
// uses-cert: stamp GOLD 7925-F458-7528-3768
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
// uses-cert: stamp GOLD 0838-890E-6AA0-0501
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
// uses-cert: stamp GOLD 436B-4864-313E-9DC4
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
// uses-cert: stamp GOLD 7264-CA16-8089-E7C8
TEST(RadioStack, StartsOnTheInternalCopyOfTheImages)
{
    const RadioStackRig rig;
    const auto images = rig.stack.health().health().images;
    ASSERT_TRUE(images.has_value());
    EXPECT_EQ(images->source, radio::SourceChoice::internal(
                                  radio::FallbackReason::Priority));
}

/// Before a boot the copy is chosen again, and still not read on U3.
// uses-cert: stamp GOLD 3CB9-8FE2-BF7E-056C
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
