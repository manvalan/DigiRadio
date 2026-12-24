// uses-cert: stamp-file GOLD CC36-6902-60E0-3095
/// @file
/// Tests of the advertised name: a suffix per board and the maintenance mark.
#include <gtest/gtest.h>

#include <string>

#include "ble_maint/device_name.hpp"
#include "device_name_test_constants.hpp"

/// The last two bytes of the address, in upper case, between the two parts.
// uses-cert: stamp GOLD DCAB-76CE-3793-08BA
TEST(DeviceName, CarriesTheLastTwoBytesOfTheMac)
{
    EXPECT_EQ(ble_maint::deviceName(ble_test::kBoardMac),
              "DigiRadio-0ABF-MAINT");
}

/// Two boards that differ in those bytes have different names.
// uses-cert: stamp GOLD A693-BE1F-9F16-3117
TEST(DeviceName, TellsTwoBoardsApart)
{
    EXPECT_NE(ble_maint::deviceName(ble_test::kBoardMac),
              ble_maint::deviceName(ble_test::kOtherBoardMac));
}
