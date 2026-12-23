// uses-cert: stamp-file GOLD 1C69-62E5-7583-FD52
/// @file
/// Tests of the lines of the BT1058 about speakers. The lines are the ones
/// measured on board 3, with invented addresses.
#include <gtest/gtest.h>

#include <string>

#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_speaker_lines.hpp"
#include "bt_test_constants.hpp"

namespace {

using bt1058::parseScanEntry;

// uses-cert: stamp GOLD 0018-3DB7-DB62-468A
TEST(BtSpeakerLines, ReadsTheMeasuredLineOfASearch)
{
    const auto entry =
        parseScanEntry("1,2,08F000000001,-57,16,EDIFIER R1280DBs");
    ASSERT_TRUE(entry.has_value());
    EXPECT_EQ(bt1058::btMacText(entry->mac), "08F000000001");
    EXPECT_EQ(entry->rssi.value(), bt1058_test::kEdifierRssi);
    EXPECT_EQ(entry->name, "EDIFIER R1280DBs");
}

// uses-cert: stamp GOLD 8CCB-E972-5590-1040
TEST(BtSpeakerLines, TheLengthKeepsTheCommasOfAName)
{
    const auto entry =
        parseScanEntry("2,2,A09A00000002,-52,9,Sala, 2 B,240408");
    ASSERT_TRUE(entry.has_value());
    EXPECT_EQ(entry->name, "Sala, 2 B");
}

// uses-cert: stamp GOLD 8A76-3F97-61A9-5B07
TEST(BtSpeakerLines, ANameMayBeEmptyOrTrimmedShort)
{
    const auto unnamed = parseScanEntry("1,2,08F000000001,-57,0,");
    ASSERT_TRUE(unnamed.has_value());
    EXPECT_TRUE(unnamed->name.empty());
    const auto trimmed = parseScanEntry("1,2,08F000000001,-57,5,Box");
    ASSERT_TRUE(trimmed.has_value());
    EXPECT_EQ(trimmed->name, "Box");
}

// uses-cert: stamp GOLD 972F-A91B-98CB-9277
TEST(BtSpeakerLines, RefusesWhatItDoesNotUnderstand)
{
    for (const char* text :
         {"E", "1,2,08F00000001,-57,1,a", "1,2,08F00000000G,-57,1,a",
          "1,2,08F000000001,loud,1,a", "1,2,08F000000001,-200,1,a",
          "1,2,08F000000001,-57,x,a", "1,2,08F000000001,-57", ""}) {
        EXPECT_FALSE(parseScanEntry(text).has_value()) << text;
    }
}

// uses-cert: stamp GOLD B2F8-7110-378D-6A10
TEST(BtSpeakerLines, AnAddressNeverSeenMakesTheLineThatConnectsIt)
{
    const auto mac = bt1058::parseBtMac("000c8a78ab62");
    ASSERT_TRUE(mac.has_value());
    EXPECT_EQ(bt1058::connectLine(*mac), "AT+A2DPCONN=000C8A78AB62\r\n");
}

// uses-cert: stamp GOLD F61C-6759-AADD-03FF
TEST(BtSpeakerLines, ALongScanLineIsKept)
{
    EXPECT_GE(bt1058::kBtLineMaxBytes, bt1058_test::kLongScanLine);
}

}  // namespace
