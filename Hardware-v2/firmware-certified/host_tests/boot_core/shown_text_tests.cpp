// uses-cert: stamp-file GOLD 23E1-34F3-6EA0-97AC
/// @file
/// Tests of a text told by a module, made fit to be shown.
#include <string>

#include <gtest/gtest.h>

#include "boot/shown_text.hpp"
#include "boot/shown_text_constants.hpp"
#include "shown_text_test_constants.hpp"

namespace {

using boot::shownText;

/// A plain version is kept as it is.
// uses-cert: stamp GOLD A3BA-A38E-03B2-0826
TEST(ShownTextTest, APlainTextStaysAsItIs)
{
    EXPECT_EQ(shownText("FSC-BT1058,V2.1.2,1", boot::kBtShownFirmwareMax),
              "FSC-BT1058,V2.1.2,1");
    EXPECT_EQ(shownText("", boot::kBtShownFirmwareMax), "");
}

/// Controls, DEL and bytes above ASCII become the stand-in.
// uses-cert: stamp GOLD 03D9-ACDB-86A6-5517
TEST(ShownTextTest, WhatIsNotPrintableBecomesTheStandIn)
{
    const std::string told{"a\x01\tb\x7f\xc3\xa8"};

    EXPECT_EQ(shownText(told, boot::kBtShownFirmwareMax), "a??b???");
}

/// What JSON would double becomes the stand-in too.
// uses-cert: stamp GOLD 3542-0F5C-3E94-0B0B
TEST(ShownTextTest, QuotesAndBackslashesBecomeTheStandIn)
{
    EXPECT_EQ(shownText(R"(x"y\z)", boot::kBtShownFirmwareMax), "x?y?z");
}

/// Only the first characters are kept.
// uses-cert: stamp GOLD 2CD9-B074-D861-2754
TEST(ShownTextTest, ALongTextIsCut)
{
    const std::string told(boot_test::kLongTold, '\x01');

    EXPECT_EQ(shownText(told, boot::kBtShownFirmwareMax),
              std::string(boot::kBtShownFirmwareMax, boot::kShownStandIn));
    EXPECT_EQ(shownText("abc", boot_test::kShortMost), "ab");
}

}  // namespace
