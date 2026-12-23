// uses-cert: stamp-file GOLD 2F62-9B6D-F00A-A01D
/// @file
/// The state of the access point shared between tasks.

#include <gtest/gtest.h>

#include <thread>

#include "ap_test_constants.hpp"
#include "setup_ap/ap_state_cell.hpp"

namespace {

using setup_ap::ApFault;
using setup_ap::ApState;
using setup_ap::ApStateCell;

/// Publishes a failure and a recovery, many times.
// uses-cert: stamp GOLD 65EE-A789-A625-82C7
void publishInTurns(ApStateCell& cell)
{
    for (int turn = 0; turn < setup_ap_test::kTurns; ++turn) {
        cell.publish(ApState::Failed, ApFault::Radio);
        cell.publish(ApState::On, ApFault::None);
    }
}

// uses-cert: stamp GOLD E487-F87A-AC85-21D4
TEST(ApStateCellTest, StartsClosedWithoutAFault)
{
    const ApStateCell cell;
    EXPECT_EQ(cell.state(), ApState::Off);
    EXPECT_EQ(cell.fault(), ApFault::None);
}

// uses-cert: stamp GOLD F2D6-EEAD-058A-4861
TEST(ApStateCellTest, GivesWhatWasPublishedLast)
{
    ApStateCell cell;
    cell.publish(ApState::Failed, ApFault::NoSecret);
    EXPECT_EQ(cell.state(), ApState::Failed);
    EXPECT_EQ(cell.fault(), ApFault::NoSecret);
}

// uses-cert: stamp GOLD 9A81-923B-00CB-C5CE
TEST(ApStateCellTest, IsReadWhileAnotherTaskPublishes)
{
    ApStateCell cell;
    std::thread writer(publishInTurns, std::ref(cell));
    for (int turn = 0; turn < setup_ap_test::kTurns; ++turn) {
        EXPECT_NE(cell.fault(), ApFault::NoSecret);
        static_cast<void>(cell.state());
    }
    writer.join();
    EXPECT_EQ(cell.state(), ApState::On);
}

}  // namespace
