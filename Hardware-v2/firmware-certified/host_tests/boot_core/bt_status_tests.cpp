// uses-cert: stamp-file GOLD A223-0ABF-DA3C-7D29
/// @file
/// Tests of the shared status of the Bluetooth module.
#include <string>

#include <gtest/gtest.h>

#include "boot/bt_status.hpp"
#include "boot/shown_text_constants.hpp"
#include "shown_text_test_constants.hpp"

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

/// The two texts the card shows are kept printable and short.
// uses-cert: stamp GOLD 2D9E-52F4-81F6-ADAA
TEST(BtStatusCellTest, TheShownTextsAreCleanedAndCut)
{
    boot::BtStatusCell cell;

    cell.reportFirmware(std::string(boot_test::kLongTold, '\x01'));
    cell.reportProfileBefore(std::string(boot_test::kLongTold, '"'));

    EXPECT_EQ(cell.firmware(),
              std::string(boot::kBtShownFirmwareMax, boot::kShownStandIn));
    EXPECT_EQ(cell.profileBefore(),
              std::string(boot::kBtShownProfileMax, boot::kShownStandIn));
}

/// The PROFILE read stays what the module said: it is saved and written back.
// uses-cert: stamp GOLD 7036-8E37-3EBB-A567
TEST(BtStatusCellTest, TheProfileReadStaysAsTold)
{
    boot::BtStatusCell cell;
    const std::string told{"\x01\"\\"};

    cell.reportProfileRead(told);

    EXPECT_EQ(cell.profileRead(), told);
}
