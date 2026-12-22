// uses-cert: stamp-file GOLD 72D3-2AE6-1C26-CDDD
/// @file
/// Host tests of the EEPROM port over the real U14 service.

#include <gtest/gtest.h>

#include "dsp_ports/u14_control_adapter.hpp"
#include "u14_bench.hpp"

namespace {

using dsp::test::commandFrom;
using platform::CommandSource;

/// The adapter over a bench whose chip holds the image.
// uses-cert: stamp GOLD A5DB-F2D6-CF96-6EE7
struct Rig {
    // uses-cert: stamp GOLD D76C-D5BD-96B3-A3DF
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
// uses-cert: stamp GOLD DF87-24AC-94B4-7EAD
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
// uses-cert: stamp GOLD B48A-7280-CBAD-C623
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
// uses-cert: stamp GOLD A093-C86E-A8F0-6490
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
