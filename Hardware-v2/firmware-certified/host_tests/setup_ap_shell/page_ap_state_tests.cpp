// uses-cert: stamp-file GOLD 821B-2CA3-198E-4AC9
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

// uses-cert: stamp GOLD 90DE-B603-F788-8F6D
TEST(PageApStateTest, IsOffBeforeAnythingIsPublished)
{
    const ApStateCell cell;
    const PageApState state(cell);
    EXPECT_EQ(state.accessPoint(), AccessPointState::Off);
}

// uses-cert: stamp GOLD 1067-B040-4E42-2EEC
TEST(PageApStateTest, IsOnOnlyWhileTheAccessPointIsOpen)
{
    ApStateCell cell;
    const PageApState state(cell);
    cell.publish(ApState::On, ApFault::None);
    EXPECT_EQ(state.accessPoint(), AccessPointState::On);
    cell.publish(ApState::Off, ApFault::None);
    EXPECT_EQ(state.accessPoint(), AccessPointState::Off);
}

// uses-cert: stamp GOLD B0C2-ACD2-68C9-D8A3
TEST(PageApStateTest, IsOffWhenTheOpeningFailed)
{
    ApStateCell cell;
    const PageApState state(cell);
    cell.publish(ApState::Failed, ApFault::Radio);
    EXPECT_EQ(state.accessPoint(), AccessPointState::Off);
}

}  // namespace
