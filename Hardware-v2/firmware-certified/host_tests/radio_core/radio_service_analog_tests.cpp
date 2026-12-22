// uses-cert: stamp-file GOLD 65C8-97C4-9810-676C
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
// uses-cert: stamp GOLD 2CAD-0EF0-01B7-5557
void expectAnalogOff(const radio::CommandStatus& status)
{
    ASSERT_FALSE(status.outcome.has_value());
    EXPECT_EQ(status.outcome.error(), radio::RadioError::AnalogOff);
    EXPECT_FALSE(status.health.lastError.has_value());
}

/// The published health holds no chip and no measure.
// uses-cert: stamp GOLD 78D3-2716-089B-E1C7
void expectForgotten(const radio::RadioHealth& health)
{
    EXPECT_EQ(health.chip.run, radio::ChipRun::NotBooted);
    EXPECT_EQ(health.chip.band, std::nullopt);
    EXPECT_FALSE(health.fm.has_value());
    EXPECT_FALSE(health.dab.has_value());
}

/// The FM command of the tests.
// uses-cert: stamp GOLD E0AE-5C69-AAC1-1305
radio::RadioCommand tuneFm()
{
    return radio::command::TuneFm{
        *radio_test::fmAt(radio_test::kMidKhz)};
}

/// Writes of the reset line that release it.
// uses-cert: stamp GOLD DC88-81D3-FF4B-DC11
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
// uses-cert: stamp GOLD 6E48-386C-2CD0-DB43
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
// uses-cert: stamp GOLD 4EF1-E9DF-9EF5-D139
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
// uses-cert: stamp GOLD 19AB-A8B3-C189-81A1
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
// uses-cert: stamp GOLD B3F9-7A65-85DE-C015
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
// uses-cert: stamp GOLD BD35-DFFE-111A-70C1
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
// uses-cert: stamp GOLD C2EB-5253-6FCD-A299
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
