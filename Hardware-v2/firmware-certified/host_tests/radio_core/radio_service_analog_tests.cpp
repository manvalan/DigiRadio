// uses-cert: stamp-file GOLD 1B17-DD68-2F7B-744C
/// @file
/// Host tests of the radio service when the analog side drops while a
/// command runs.

#include <cstddef>

#include <gtest/gtest.h>

#include "fm_test_values.hpp"
#include "service_rig.hpp"

namespace {

using radio_test::Journal;
using radio_test::ServiceRig;
using radio_test::Step;

/// The command that boots FM.
const radio::RadioCommand kBootFm = radio::command::Boot{radio::Band::Fm};

/// The command failed because the analog side went away.
// uses-cert: stamp GOLD 620B-99B1-F96F-B1E2
void expectAnalogOff(const radio::CommandStatus& status)
{
    ASSERT_FALSE(status.outcome.has_value());
    EXPECT_EQ(status.outcome.error(), radio::RadioError::AnalogOff);
    EXPECT_FALSE(status.health.lastError.has_value());
}

/// The published health holds no chip and no measure.
// uses-cert: stamp GOLD C144-B0D9-0962-F08B
void expectForgotten(const radio::RadioHealth& health)
{
    EXPECT_EQ(health.chip.run, radio::ChipRun::NotBooted);
    EXPECT_EQ(health.chip.band, std::nullopt);
    EXPECT_FALSE(health.fm.has_value());
    EXPECT_FALSE(health.dab.has_value());
}

/// The FM command of the tests.
// uses-cert: stamp GOLD 0F5D-4D21-2112-F915
radio::RadioCommand tuneFm()
{
    return radio::command::TuneFm{
        *radio_test::fmAt(radio_test::kMidKhz), radio::TuneOrigin::Person};
}

/// Writes of the reset line that release it.
// uses-cert: stamp GOLD 3A93-6732-0366-3CCF
std::size_t releases(const Journal& journal)
{
    std::size_t count = 0;
    for (const auto& each : journal) {
        if (each.step == Step::Rstb && each.value != 0) {
            ++count;
        }
    }
    return count;
}

}  // namespace

/// The section drops between the two levels of the reset: the line is not
/// released and the bus is not used.
// uses-cert: stamp GOLD 84BE-000D-F633-61CF
TEST(RadioServiceAnalog, ADropDuringTheResetNeverReleasesTheChip)
{
    ServiceRig rig;
    rig.wires.delay.duringWait([&] { rig.seams.analog.on = false; });
    expectAnalogOff(rig.service.handle(kBootFm));
    EXPECT_EQ(releases(rig.bench.journal), 0);
    EXPECT_EQ(rig.chip.transfers(), 0);
}

/// The section drops during a transfer of the boot: it is the last one and
/// the reset line is not written any more.
// uses-cert: stamp GOLD 0C53-619A-F99F-BB7B
TEST(RadioServiceAnalog, ADropMidBootStopsBusAndLine)
{
    ServiceRig rig;
    std::size_t lines = 0;
    rig.chip.duringTransfer([&] {
        rig.seams.analog.on = false;
        lines = rig.bench.journal.size();
    });
    expectAnalogOff(rig.service.handle(kBootFm));
    EXPECT_EQ(rig.chip.transfers(), 1);
    for (std::size_t at = lines; at < rig.bench.journal.size(); ++at) {
        EXPECT_NE(rig.bench.journal[at].step, Step::Rstb);
    }
}

/// An off and on unseen but for the epoch stops the bus too.
// uses-cert: stamp GOLD F117-D003-877D-DD7B
TEST(RadioServiceAnalog, ANewPowerOnMidBootStopsTheBus)
{
    ServiceRig rig;
    rig.chip.duringTransfer([&] {
        rig.seams.analog.cycles = rig.seams.analog.cycles.next();
    });
    expectAnalogOff(rig.service.handle(kBootFm));
    EXPECT_EQ(rig.chip.transfers(), 1);
}

/// The section drops during the last transfer of a tune that works: the
/// health shows no chip and no measure, and the command is AnalogOff.
// uses-cert: stamp GOLD 694A-40FC-B435-9A02
TEST(RadioServiceAnalog, ADropAtTheLastTransferPublishesNoChip)
{
    ServiceRig probe;
    ASSERT_TRUE(probe.service.handle(tuneFm()).outcome.has_value());
    const std::size_t last = probe.chip.transfers();
    ServiceRig rig;
    rig.chip.duringTransfer([&] {
        rig.seams.analog.on = rig.chip.transfers() < last;
    });
    const auto status = rig.service.handle(tuneFm());
    expectAnalogOff(status);
    EXPECT_EQ(status.health.analog, radio::AnalogSupply::Off);
    expectForgotten(status.health);
    EXPECT_EQ(rig.chip.transfers(), last);
}

/// A power cycle inside a command loses the chip as well; the next command
/// boots it again.
// uses-cert: stamp GOLD 39DB-C22B-E69E-82A0
TEST(RadioServiceAnalog, APowerCycleDuringACommandForgetsTheChip)
{
    ServiceRig rig;
    ASSERT_TRUE(rig.service.handle(tuneFm()).outcome.has_value());
    rig.chip.duringTransfer([&] { rig.seams.analog.cycles =
            rig.seams.analog.cycles.next(); });
    const auto status = rig.service.handle(radio::command::Refresh{});
    expectAnalogOff(status);
    EXPECT_EQ(status.health.analog, radio::AnalogSupply::On);
    expectForgotten(status.health);
    rig.chip.duringTransfer({});
    EXPECT_TRUE(rig.service.handle(tuneFm()).outcome.has_value());
}


/// With the analog side off no command reaches the runner: not even the
/// waits of a boot happen.
// uses-cert: stamp GOLD 4B39-880D-494D-9255
TEST(RadioServiceAnalog, ACommandWithAnalogOffNeverReachesTheRunner)
{
    ServiceRig rig;
    rig.seams.analog.on = false;
    expectAnalogOff(rig.service.handle(tuneFm()));
    expectAnalogOff(rig.service.handle(
        radio::command::Calibration{radio::command::ApplyCrystal{}}));
    EXPECT_TRUE(rig.bench.journal.empty());
    EXPECT_EQ(rig.chip.transfers(), 0);
}
