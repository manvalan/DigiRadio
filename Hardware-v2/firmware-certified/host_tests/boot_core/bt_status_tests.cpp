// uses-cert: stamp-file GOLD BCB7-1414-CDC1-9A33
/// @file
/// Tests of the shared status of the Bluetooth module.
#include <gtest/gtest.h>

#include "boot/bt_status.hpp"

/// A new cell says the service has not started.
// uses-cert: stamp GOLD 64D1-F61C-D1C3-B60F
TEST(BtStatusCellTest, StartsAsNotStarted)
{
    const boot::BtStatusCell cell;

    EXPECT_EQ(cell.get(), boot::BtStatus::NotStarted);
}

/// The cell gives back the status last set.
// uses-cert: stamp GOLD 6C77-186B-B414-E4D7
TEST(BtStatusCellTest, GivesBackTheLastStatus)
{
    boot::BtStatusCell cell;

    cell.set(boot::BtStatus::Ready);
    EXPECT_EQ(cell.get(), boot::BtStatus::Ready);
    cell.set(boot::BtStatus::NoAnswer);
    EXPECT_EQ(cell.get(), boot::BtStatus::NoAnswer);
}
