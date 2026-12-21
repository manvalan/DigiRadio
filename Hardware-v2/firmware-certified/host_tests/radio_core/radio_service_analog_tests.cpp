// uses-cert: stamp-file GOLD D1ED-480C-CB1E-31DC
/// @file
/// Host tests of the radio service when the analog side drops while a
/// command runs.

#include <cstddef>

#include <gtest/gtest.h>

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
// uses-cert: stamp GOLD FD0C-40BF-219B-3263
TEST(RadioServiceAnalog, ANewPowerOnMidBootStopsTheBus)
{
    ServiceRig rig;
    rig.chip.duringTransfer([&] { ++rig.seams.analog.cycles; });
    expectAnalogOff(rig.service.handle(kBootFm));
    EXPECT_EQ(rig.chip.transfers(), 1);
}
