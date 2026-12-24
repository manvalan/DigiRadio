// uses-cert: stamp-file GOLD 80B6-1E23-47BC-DCE8
/// @file
/// Host tests of the EEPROM port over the real U14 service.

#include <gtest/gtest.h>

#include "dsp_ports/u14_control_adapter.hpp"
#include "u14_bench.hpp"

namespace {

using dsp::test::commandFrom;
using platform::CommandSource;

/// The adapter over a bench whose chip holds the image.
// uses-cert: stamp GOLD 7062-84E7-360C-5E0E
struct Rig {
    // uses-cert: stamp GOLD 6FAB-4C61-9574-BE25
    Rig()
    {
        bench.task.tick();
        bench.chip.link.store(bench.data.bootBytes);
    }

    dsp::test::U14Bench bench;
    dsp_ports::U14ControlAdapter adapter{bench.u14};
};

}  // namespace

/// The whole path: command, task, report.
// uses-cert: stamp GOLD 2C96-115B-E1B3-C5F5
TEST(U14ControlAdapter, ReadsOnACommandAndShowsTheVerdict)
{
    Rig rig;
    ASSERT_TRUE(rig.adapter.read(commandFrom(CommandSource::Http)));
    EXPECT_EQ(rig.adapter.status()->phase, api::U14Work::Preparing);
    rig.bench.finish();
    const auto view = rig.adapter.status();
    ASSERT_TRUE(view);
    EXPECT_EQ(view->state, api::U14Verdict::Same);
    EXPECT_EQ(view->phase, api::U14Work::Idle);
    EXPECT_FALSE(view->reason);
    EXPECT_EQ(view->signature, std::byte{dsp::kU14SignatureValue});
    EXPECT_TRUE(view->observed);
    EXPECT_TRUE(view->checkedAt);
}

/// Refusals keep their port failure and nothing reaches the chip.
// uses-cert: stamp GOLD 5076-E506-F1D0-96F4
TEST(U14ControlAdapter, RefusalsAreFailuresOfThePort)
{
    Rig rig;
    const auto http = commandFrom(CommandSource::Http);
    EXPECT_EQ(rig.adapter.read(commandFrom(CommandSource::Ble)).error(),
        api::PortFailure::Rejected);
    rig.bench.others.ota.receiving = true;
    EXPECT_EQ(rig.adapter.read(http).error(), api::PortFailure::Rejected);
    rig.bench.others.ota.receiving = false;
    rig.bench.dsp.board.power.switchOff();
    EXPECT_EQ(rig.adapter.read(http).error(), api::PortFailure::AnalogOff);
    EXPECT_TRUE(rig.bench.chip.link.commands.empty());
}

/// A read that did not finish says why.
// uses-cert: stamp GOLD F9FD-BEAC-04F3-A213
TEST(U14ControlAdapter, ShowsTheReasonOfAFailure)
{
    Rig rig;
    ASSERT_TRUE(rig.adapter.read(commandFrom(CommandSource::Http)));
    rig.bench.others.bridge.now = dsp::BridgeState::Listening;
    rig.bench.finish();
    EXPECT_EQ(rig.adapter.status()->reason, api::U14Reason::BridgeActive);
    rig.bench.others.bridge.now = dsp::BridgeState::Closed;
    rig.bench.chip.link.failAt = 1;
    ASSERT_TRUE(rig.adapter.read(commandFrom(CommandSource::Http)));
    rig.bench.finish();
    EXPECT_EQ(rig.adapter.status()->reason, api::U14Reason::Bus);
}
