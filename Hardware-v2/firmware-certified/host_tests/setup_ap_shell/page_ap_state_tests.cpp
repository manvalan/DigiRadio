// uses-cert: stamp-file GOLD E3FE-089F-5C51-6AE4
/// @file
/// The state of the access point as the pages of the radio see it.

#include <gtest/gtest.h>

#include "setup_ap/ap_state_cell.hpp"
#include "setup_ap_shell/page_ap_state.hpp"

namespace {

using net_shell::AccessPointState;
using setup_ap::ApFault;
using setup_ap::ApState;
using setup_ap::ApStateCell;
using setup_ap_shell::PageApState;

// uses-cert: stamp GOLD DFF7-8B14-FFFE-7651
TEST(PageApStateTest, IsOffBeforeAnythingIsPublished)
{
    const ApStateCell cell;
    const PageApState state(cell);
    EXPECT_EQ(state.accessPoint(), AccessPointState::Off);
}

// uses-cert: stamp GOLD 5124-CC2A-C64F-E0DD
TEST(PageApStateTest, IsOnOnlyWhileTheAccessPointIsOpen)
{
    ApStateCell cell;
    const PageApState state(cell);
    cell.publish(ApState::On, ApFault::None);
    EXPECT_EQ(state.accessPoint(), AccessPointState::On);
    cell.publish(ApState::Off, ApFault::None);
    EXPECT_EQ(state.accessPoint(), AccessPointState::Off);
}

// uses-cert: stamp GOLD E4B6-E008-ADDC-9A45
TEST(PageApStateTest, IsOffWhenTheOpeningFailed)
{
    ApStateCell cell;
    const PageApState state(cell);
    cell.publish(ApState::Failed, ApFault::Radio);
    EXPECT_EQ(state.accessPoint(), AccessPointState::Off);
}

}  // namespace
