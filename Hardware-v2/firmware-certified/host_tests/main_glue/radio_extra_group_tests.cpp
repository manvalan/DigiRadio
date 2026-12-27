// uses-cert: stamp-file GOLD 74C9-CCA2-ADD0-DD68
/// @file
/// The health group "radio_extra" that main builds: accepted, the slides
/// null until the radio exists, and no part null at its longest.

#include <gtest/gtest.h>

#include <string>
#include <string_view>

#include "boot/health_section_constants.hpp"
#include "boot/json_constants.hpp"
#include "fake_radio_health_source.hpp"
#include "radio/slide_health_box.hpp"
#include "radio_extra_member.hpp"
#include "radio_health/longest_radio_health.hpp"
#include "section_text.hpp"

// uses-cert: stamp GOLD 040D-4265-31F3-4580
TEST(RadioExtraGroup, TheGroupOfMainIsAccepted)
{
    const radio_test::FakeRadioHealthSource radio;
    const firmware::RadioExtraMember member{radio};
    EXPECT_TRUE(member.group.has_value());
    EXPECT_EQ(member.section.name().text(), "radio_extra");
}

/// Before the start builds the radio the slides are null; then they show
/// what the radio task published.
// uses-cert: stamp GOLD 87EE-68BC-7F2D-21E6
TEST(RadioExtraGroup, ShowsTheSlidesOnceBound)
{
    const radio_test::FakeRadioHealthSource radio;
    firmware::RadioExtraMember member{radio};
    EXPECT_EQ(boot_test::textOf(member.section.renderValue()),
              R"({"store":null,"xtal":null,"slides":null})");
    radio::SlideHealthBox box;
    box.publish(radio::SlideHealth{radio::SlideMemoryState::None, {}});
    member.bindSlides(box);
    EXPECT_EQ(boot_test::textOf(member.section.renderValue()),
              R"({"store":null,"xtal":null,)"
              R"("slides":{"memory":"none","shown":0,"dropped":0}})");
}

/// Every part at its longest keeps its value: none is null and the group
/// fits one section.
// uses-cert: stamp GOLD F02B-1408-EB2F-A1B1
TEST(RadioExtraGroup, NoPartIsNullAtItsLongest)
{
    radio_test::FakeRadioHealthSource radio;
    radio.value = radio_health_test::longestRadio();
    firmware::RadioExtraMember member{radio};
    radio::SlideHealthBox box;
    box.publish(radio_health_test::widestSlides());
    member.bindSlides(box);
    const auto value = member.section.renderValue();
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(value->text().find(boot::kJsonNull), std::string_view::npos);
    EXPECT_LE(value->text().size(), boot::kMaxHealthSectionBytes);
}
