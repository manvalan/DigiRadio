// uses-cert: stamp-file GOLD CBC4-F244-9F37-3C81
/// @file
/// Tests of the shared status of the maintenance BLE.
#include <gtest/gtest.h>

#include "boot/ble_status.hpp"

/// A new cell says the BLE has not started.
// uses-cert: stamp GOLD 949C-512A-0BD2-D983
TEST(BleStatusCellTest, StartsAsNotStarted)
{
    const boot::BleStatusCell cell;

    EXPECT_EQ(cell.get(), boot::BleStatus::NotStarted);
}

/// The cell gives back the status last set.
// uses-cert: stamp GOLD E76E-F0EF-EDDB-9061
TEST(BleStatusCellTest, GivesBackTheLastStatus)
{
    boot::BleStatusCell cell;

    cell.set(boot::BleStatus::Running);
    EXPECT_EQ(cell.get(), boot::BleStatus::Running);
    cell.set(boot::BleStatus::RecordCorrupt);
    EXPECT_EQ(cell.get(), boot::BleStatus::RecordCorrupt);
}

/// Failures add up until the stack works again, whatever the status does.
// uses-cert: stamp GOLD F644-FF58-AB00-EB91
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
