// uses-cert: stamp-file GOLD D6FA-08E0-8A25-FB8B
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
// uses-cert: stamp GOLD 943E-0332-8B95-EFF6
void publishInTurns(ApStateCell& cell)
{
    for (int turn = 0; turn < setup_ap_test::kTurns; ++turn) {
        cell.publish(ApState::Failed, ApFault::Radio);
        cell.publish(ApState::On, ApFault::None);
    }
}

// uses-cert: stamp GOLD F2D1-1F2A-ACC0-B739
TEST(ApStateCellTest, StartsClosedWithoutAFault)
{
    const ApStateCell cell;
    EXPECT_EQ(cell.state(), ApState::Off);
    EXPECT_EQ(cell.fault(), ApFault::None);
}

// uses-cert: stamp GOLD 1C87-1FD6-552A-B206
TEST(ApStateCellTest, GivesWhatWasPublishedLast)
{
    ApStateCell cell;
    cell.publish(ApState::Failed, ApFault::NoSecret);
    EXPECT_EQ(cell.state(), ApState::Failed);
    EXPECT_EQ(cell.fault(), ApFault::NoSecret);
}

// uses-cert: stamp GOLD 72AD-5D52-1DD0-EA08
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
