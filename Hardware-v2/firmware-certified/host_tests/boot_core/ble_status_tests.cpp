// uses-cert: stamp-file GOLD 7710-5BBA-9654-778A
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

/// Failures add up until the stack works again, whatever the status does.
// uses-cert: stamp GOLD F3CF-B413-649E-A361
TEST(BleStatusCellTest, CountsTheFailuresInARow)
{
    boot::BleStatusCell cell;
    EXPECT_EQ(cell.stackFailuresInARow(), 0U);

    cell.countStackFailure();
    cell.set(boot::BleStatus::Running);
    cell.countStackFailure();
    EXPECT_EQ(cell.stackFailuresInARow(), 2U);

    cell.clearStackFailures();
    EXPECT_EQ(cell.stackFailuresInARow(), 0U);
}
