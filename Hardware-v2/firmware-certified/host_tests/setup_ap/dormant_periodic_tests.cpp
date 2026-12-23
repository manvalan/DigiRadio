// uses-cert: stamp-file GOLD 624D-D093-B0B4-413D
/// @file
/// The access point on the Wi-Fi task: dormant until woken, then publishing
/// in the cell the pages and the health card read.

#include <gtest/gtest.h>

#include "boot/periodic_compose.hpp"
#include "controller_rig.hpp"
#include "section_text.hpp"
#include "setup_ap/dormant_periodic.hpp"
#include "setup_ap/setup_ap_section.hpp"
#include "setup_ap_shell/page_ap_state.hpp"

namespace {

using setup_ap::DormantPeriodic;
using namespace setup_ap_test;

/// Stands for the join and the roaming, which come first on the task.
// uses-cert: stamp GOLD 9DDB-8C66-2334-ED2E
class CountingWork final : public core::IPeriodic {
public:
    /// Ticks received.
    int ticks = 0;

    /// Counts the tick.
    // uses-cert: stamp GOLD 63EF-078E-3375-BB4E
    void tick(core::Instant<core::ms>) override { ++ticks; }
};

// uses-cert: stamp GOLD 9483-979B-4527-E65B
TEST(DormantPeriodicTest, LeavesTheAccessPointClosedUntilWoken)
{
    ControllerRig rig;
    CountingWork joining;
    DormantPeriodic gate(rig.controller);
    boot::PeriodicPair task(joining, gate);
    task.tick(test_time::at(kStart));
    EXPECT_EQ(joining.ticks, 1);
    EXPECT_TRUE(rig.accessPoint.calls.empty());
}

// uses-cert: stamp GOLD E33E-1C4D-ABA2-02F7
TEST(DormantPeriodicTest, OnceWokenOpensAndPagesAndHealthSeeIt)
{
    ControllerRig rig;
    DormantPeriodic gate(rig.controller);
    const setup_ap_shell::PageApState page(rig.state);
    const setup_ap::SetupApSection section(rig.state);
    const auto closed = boot_test::textOf(section.renderValue());
    gate.wake();
    gate.tick(test_time::at(kStart));
    EXPECT_EQ(rig.accessPoint.calls.size(), 1U);
    EXPECT_EQ(page.accessPoint(), net_shell::AccessPointState::On);
    EXPECT_NE(boot_test::textOf(section.renderValue()), closed);
}

}  // namespace
