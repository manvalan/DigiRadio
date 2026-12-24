// uses-cert: stamp-file GOLD 4675-38F2-2D48-EDAD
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
// uses-cert: stamp GOLD F0C9-C5A3-BAE7-6636
class CountingWork final : public core::IPeriodic {
public:
    /// Ticks received.
    int ticks = 0;

    /// Counts the tick.
    // uses-cert: stamp GOLD 22A4-C92F-FFF8-2D9D
    void tick(core::Instant<core::ms>) override { ++ticks; }
};

// uses-cert: stamp GOLD 94F3-7EEF-48E7-DB1C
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

// uses-cert: stamp GOLD 92BA-1D4A-F443-0CC9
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
