// uses-cert: stamp-file GOLD 3085-B867-C7B6-557F
/// @file
/// Host tests of the "slides" part of the health group "radio_extra".

#include <gtest/gtest.h>

#include <array>
#include <limits>
#include <string>

#include "boot/group_health_section.hpp"
#include "boot/health_group_constants.hpp"
#include "radio/slide_health_box.hpp"
#include "radio_health/slide_health_constants.hpp"
#include "radio_health/slide_health_section.hpp"
#include "slide_test_constants.hpp"
#include "../section_text.hpp"

namespace {

/// The object with the widest numbers it can have.
constexpr char kWidestSlides[] =
    R"({"memory":"psram","shown":4294967295,"dropped":4294967295})";

/// A box with this memory and these counters published.
/// The box is the real one: the section reads it as the HTTP task does.
// uses-cert: stamp GOLD 550C-6415-09A3-DC56
void publish(radio::SlideHealthBox& box, radio::SlideMemoryState memory,
             radio::SlideCounters counters)
{
    box.publish(radio::SlideHealth{memory, counters});
}

}  // namespace

/// The part reads as the slides of the radio.
// uses-cert: stamp GOLD BBB7-ED1F-B2AA-6B6E
TEST(SlideHealthSection, IsTheSlidesPart)
{
    const radio::SlideHealthBox box;
    const radio_health::SlideHealthSection section(box);
    EXPECT_EQ(section.name().text(), "slides");
}

/// Before the radio publishes: no memory, nothing counted.
// uses-cert: stamp GOLD F4F1-7D51-54C4-A507
TEST(SlideHealthSection, RendersNoMemoryAndZeros)
{
    const radio::SlideHealthBox box;
    const radio_health::SlideHealthSection section(box);
    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"memory":"none","shown":0,"dropped":0})");
}

/// A slideshow in the PSRAM with its counters.
// uses-cert: stamp GOLD AA27-EE2B-8271-072A
TEST(SlideHealthSection, RendersThePsramAndTheCounters)
{
    radio::SlideHealthBox box;
    publish(box, radio::SlideMemoryState::Psram,
            {radio_test::kShownSlides, radio_test::kDroppedGroups});
    const radio_health::SlideHealthSection section(box);
    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"memory":"psram","shown":7,"dropped":3})");
}

/// A failed allocation: no memory, and the data the radio refused.
// uses-cert: stamp GOLD 3B6A-9B76-A00E-346D
TEST(SlideHealthSection, RendersAFailedAllocation)
{
    radio::SlideHealthBox box;
    publish(box, radio::SlideMemoryState::None,
            {0, radio_test::kDroppedGroups});
    const radio_health::SlideHealthSection section(box);
    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"memory":"none","shown":0,"dropped":3})");
}

/// Every memory state has a name.
// uses-cert: stamp GOLD CCD1-A890-1A33-D052
TEST(SlideHealthSection, NamesEveryMemoryState)
{
    EXPECT_EQ(radio_health::kSlideMemoryNames.size(),
              static_cast<std::size_t>(radio::SlideMemoryState::None) + 1);
}

/// The widest counters keep the member within its share of the group.
// uses-cert: stamp GOLD 2AC4-95DD-4673-B700
TEST(SlideHealthSection, FitsTheLimitAtItsLongest)
{
    radio::SlideHealthBox box;
    const std::uint32_t most = std::numeric_limits<std::uint32_t>::max();
    publish(box, radio::SlideMemoryState::Psram, {most, most});
    const auto value = radio_health::SlideHealthSection(box).renderValue();
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(value->text(), kWidestSlides);
    const std::string member =
        std::string(R"("slides":)") + std::string(value->text());
    EXPECT_LE(member.size(), boot::kSlidesPartBytes);
}

/// A group writes it as its part.
// uses-cert: stamp GOLD 566A-ECDA-F4C5-FEE9
TEST(SlideHealthSection, IsWrittenInAGroup)
{
    radio::SlideHealthBox box;
    publish(box, radio::SlideMemoryState::Psram, {});
    const radio_health::SlideHealthSection section(box);
    const std::array<const boot::IHealthSection*, 1> parts{&section};
    const auto group = boot::GroupHealthSection::make(
        boot::SectionName::fixed("radio_extra"), parts);
    ASSERT_TRUE(group.has_value());
    EXPECT_EQ(boot_test::textOf(group->renderValue()),
              R"({"slides":{"memory":"psram","shown":0,"dropped":0}})");
}
