// uses-cert: stamp-file GOLD 6C5F-EBB0-492A-A439
/// @file
/// Tests of the shared status of the maintenance BLE.
#include <gtest/gtest.h>

#include "boot/ble_status.hpp"

/// A new cell says the BLE has not started.
// uses-cert: stamp GOLD DC8C-5BC8-7802-E52E
TEST(BleStatusCellTest, StartsAsNotStarted)
{
    const boot::BleStatusCell cell;

    EXPECT_EQ(cell.get(), boot::BleStatus::NotStarted);
}

/// The cell gives back the status last set.
// uses-cert: stamp GOLD C0C2-8110-57DE-F10B
TEST(BleStatusCellTest, GivesBackTheLastStatus)
{
    boot::BleStatusCell cell;

    cell.set(boot::BleStatus::Running);
    EXPECT_EQ(cell.get(), boot::BleStatus::Running);
    cell.set(boot::BleStatus::RecordCorrupt);
    EXPECT_EQ(cell.get(), boot::BleStatus::RecordCorrupt);
}
