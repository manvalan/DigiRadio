// uses-cert: stamp-file GOLD B23F-6348-FC4D-B0C5
/// @file
/// Host tests of the whole radio over fakes of the board.

#include <gtest/gtest.h>

#include "../boot_shell/fake_timing_apis.hpp"
#include "radio_stack_rig.hpp"

namespace {

using platform_test::FakeGpioPin;
using radio_shell_test::RadioStackRig;

/// A DAB channel of the plan.
constexpr std::uint8_t kAnyChannel = 1;

/// The instant the board starts from.
constexpr core::Instant<core::ms> kBootInstant{core::Delay<core::ms>{0}};

}  // namespace

/// With the analog side off a turn of the task uses no line and no bus.
// uses-cert: stamp GOLD 009E-8F0A-1491-F658
TEST(RadioStack, AnalogOffTouchesNothing)
{
    RadioStackRig rig;
    rig.stack.task().step();
    EXPECT_TRUE(rig.board.rstb.calls().empty());
    EXPECT_TRUE(rig.board.smode.calls().empty());
    EXPECT_EQ(rig.board.spi.reopened, 0);
    EXPECT_EQ(rig.board.spi.transfers, 0);
    EXPECT_FALSE(rig.stack.health().health().analog);
}

/// Powered by a person, a boot selects SPI, opens the bus and drives the
/// chip; a mute chip is left in reset.
// uses-cert: stamp GOLD 56C2-DC5C-F581-AD4D
TEST(RadioStack, BootsThroughTheGatedLines)
{
    RadioStackRig rig;
    rig.powerOn();
    rig.system.signals.duringWait = [&] { rig.stack.task().step(); };
    rig.stack.task().step();
    const auto tuned = rig.stack.tuner().tune(
        {.band = api::TunerBand::Dab, .freqIndex = kAnyChannel});
    EXPECT_FALSE(tuned.has_value());
    EXPECT_EQ(rig.board.smode.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(rig.board.rstb.outputLevel(), radio::kRstbAsserted);
    EXPECT_EQ(rig.board.spi.reopened, 1);
    EXPECT_GT(rig.board.spi.transfers, 0);
}

/// The task is supervised before it exists.
// uses-cert: stamp GOLD 01E0-C9C9-F5AE-5E7A
TEST(RadioStack, StartRegistersTheHeartbeatAndCreatesTheTask)
{
    RadioStackRig rig;
    ASSERT_TRUE(rig.stack.start().has_value());
    ASSERT_TRUE(rig.system.tasks.started().has_value());
    EXPECT_EQ(rig.system.tasks.started()->stackWords,
              radio_shell::kRadioTaskStackBytes);
    EXPECT_TRUE(
        rig.system.monitor.beat(radio_shell::kRadioTaskId, kBootInstant)
                    .has_value());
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
// uses-cert: stamp GOLD 8713-29BA-26D0-71FD
TEST(RadioStack, StartNeedsItsHeartbeatSlot)
{
    RadioStackRig rig;
    auto& monitor = rig.system.monitor;
    ASSERT_TRUE(
        monitor.registerTask(radio_shell::kRadioTaskId, kBootInstant)
            .has_value());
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
