// uses-cert: stamp-file GOLD FBF9-F08E-2C97-098F
/// @file
/// The health group "radio_extra" that main builds: accepted, the scan
/// null until the radio exists, and no part null at its longest.

#include <gtest/gtest.h>

#include <string>
#include <string_view>

#include "boot/health_section_constants.hpp"
#include "boot/json_constants.hpp"
#include "fake_radio_health_source.hpp"
#include "fake_radio_time.hpp"
#include "radio/radio_health_constants.hpp"
#include "radio/scan_box.hpp"
#include "radio_extra_member.hpp"
#include "radio_health/longest_radio_health.hpp"
#include "radio_health/longest_scan.hpp"
#include "section_text.hpp"

// uses-cert: stamp GOLD 040D-4265-31F3-4580
TEST(RadioExtraGroup, TheGroupOfMainIsAccepted)
{
    const radio_test::FakeRadioHealthSource radio;
    const firmware::RadioExtraMember member{radio};
    EXPECT_TRUE(member.group.has_value());
    EXPECT_EQ(member.section.name().text(), "radio_extra");
}

/// Before the start builds the radio the scan is null; then it shows what
/// the radio task published.
// uses-cert: stamp GOLD B7FA-D719-A187-5C6A
TEST(RadioExtraGroup, ShowsTheScanOnceBound)
{
    const radio_test::FakeRadioHealthSource radio;
    firmware::RadioExtraMember member{radio};
    EXPECT_EQ(boot_test::textOf(member.section.renderValue()),
              R"({"store":null,"scan":null})");
    radio_test::FakeRadioTime time;
    const radio::ScanBox box{time};
    member.bindScan(box);
    EXPECT_EQ(boot_test::textOf(member.section.renderValue()),
              R"({"store":null,"scan":{"state":"idle","kind":"full",)"
              R"("ms":0,"complete":true}})");
}

/// Every part at its longest keeps its value: the store with three images
/// with a bad CRC and the longest reason, the scan with the longest error.
/// None is null and the group fits one section.
// uses-cert: stamp GOLD 3842-888F-4417-DF67
TEST(RadioExtraGroup, NoPartIsNullAtItsLongest)
{
    radio_test::FakeRadioHealthSource radio;
    radio.value = radio_health_test::longestRadio();
    firmware::RadioExtraMember member{radio};
    radio_health_test::FixedScanSource scan;
    scan.value = radio_health_test::longestScan(
        boot_test::longestOf<radio::RadioError>(radio::kRadioErrorNames));
    member.bindScan(scan);
    const auto value = member.section.renderValue();
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(value->text().find(boot::kJsonNull), std::string_view::npos);
    EXPECT_LE(value->text().size(), boot::kMaxHealthSectionBytes);
}
