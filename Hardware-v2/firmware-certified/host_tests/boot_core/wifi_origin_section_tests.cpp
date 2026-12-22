// uses-cert: stamp-file GOLD CBCE-40B2-1C03-7653
/// @file
/// Host tests of the "wifi_origin" member of the health card.

#include <gtest/gtest.h>

#include "boot/wifi_origin_section.hpp"

// uses-cert: stamp GOLD 5736-3B56-3154-FC71
TEST(WifiOriginSection, IsNamedWifiOrigin)
{
    const boot::WifiStatusCell status;
    const boot::WifiOriginSection section(status);

    EXPECT_EQ(section.name().text(), "wifi_origin");
}

// uses-cert: stamp GOLD A8F2-22CB-2BB2-08BF
TEST(WifiOriginSection, ShowsTheStorePublishedLast)
{
    boot::WifiStatusCell status;
    const boot::WifiOriginSection section(status);
    ASSERT_TRUE(section.renderValue());
    EXPECT_EQ(section.renderValue()->text(), "\"prod\"");

    status.publishOrigin(boot::CredentialOrigin::Safe);

    ASSERT_TRUE(section.renderValue());
    EXPECT_EQ(section.renderValue()->text(), "\"safe\"");
}
