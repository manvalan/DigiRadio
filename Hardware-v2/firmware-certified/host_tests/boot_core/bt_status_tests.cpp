// uses-cert: stamp-file GOLD A9D1-6757-F6D3-8042
/// @file
/// Tests of the shared status of the Bluetooth module.
#include <gtest/gtest.h>

#include "boot/bt_status.hpp"

/// A new cell says the service has not started.
// uses-cert: stamp GOLD 8BB1-EE79-FF58-AB40
TEST(BtStatusCellTest, StartsAsNotStarted)
{
    const boot::BtStatusCell cell;

    EXPECT_EQ(cell.get(), boot::BtStatus::NotStarted);
}

/// The cell gives back the status last set.
// uses-cert: stamp GOLD BAF2-C2EF-71CC-1EC0
TEST(BtStatusCellTest, GivesBackTheLastStatus)
{
    boot::BtStatusCell cell;

    cell.set(boot::BtStatus::Ready);
    EXPECT_EQ(cell.get(), boot::BtStatus::Ready);
    cell.set(boot::BtStatus::NoAnswer);
    EXPECT_EQ(cell.get(), boot::BtStatus::NoAnswer);
}
