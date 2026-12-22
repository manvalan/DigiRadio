// uses-cert: stamp-file GOLD 6E3C-19D9-1B00-EEE3
/// @file
/// Tests of the advertised name: a suffix per board and the maintenance mark.
#include <gtest/gtest.h>

#include <string>

#include "ble_maint/device_name.hpp"
#include "device_name_test_constants.hpp"

/// The last two bytes of the address, in upper case, between the two parts.
// uses-cert: stamp GOLD B899-C994-743B-7C20
TEST(DeviceName, CarriesTheLastTwoBytesOfTheMac)
{
    EXPECT_EQ(ble_maint::deviceName(ble_test::kBoardMac),
              "DigiRadio-0ABF-MAINT");
}

/// Two boards that differ in those bytes have different names.
// uses-cert: stamp GOLD 69A0-1198-46DC-F841
TEST(DeviceName, TellsTwoBoardsApart)
{
    EXPECT_NE(ble_maint::deviceName(ble_test::kBoardMac),
              ble_maint::deviceName(ble_test::kOtherBoardMac));
}
