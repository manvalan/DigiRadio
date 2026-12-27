// uses-cert: stamp-file GOLD 46F0-E335-B549-39B7
/// @file
/// Host tests of the "radio_slides" section of the health card.

#include <gtest/gtest.h>

#include <array>
#include <limits>
#include <string>

#include "boot/health_render.hpp"
#include "boot/health_section_constants.hpp"
#include "boot/health_sections.hpp"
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

/// The section reads as the slides of the radio.
// uses-cert: stamp GOLD FD5C-7949-2568-C435
TEST(SlideHealthSection, IsTheRadioSlidesMember)
{
    const radio::SlideHealthBox box;
    const radio_health::SlideHealthSection section(box);
    EXPECT_EQ(section.name().text(), "radio_slides");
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

/// The widest counters keep the object far within the limit of a section.
// uses-cert: stamp GOLD 2B94-1BEB-54E9-E454
TEST(SlideHealthSection, FitsTheLimitAtItsLongest)
{
    radio::SlideHealthBox box;
    const std::uint32_t most = std::numeric_limits<std::uint32_t>::max();
    publish(box, radio::SlideMemoryState::Psram, {most, most});
    const auto value = radio_health::SlideHealthSection(box).renderValue();
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(value->text(), kWidestSlides);
    EXPECT_LE(value->text().size(), boot::kMaxHealthSectionBytes);
}

/// The card writes it as its own member.
// uses-cert: stamp GOLD 2892-D8F4-B703-B097
TEST(SlideHealthSection, IsWrittenInTheCard)
{
    radio::SlideHealthBox box;
    publish(box, radio::SlideMemoryState::Psram, {});
    const radio_health::SlideHealthSection section(box);
    const std::array<const boot::IHealthSection*, 1> list{&section};
    const auto sections = boot::HealthSections::create(list);
    ASSERT_TRUE(sections.has_value());
    const std::string card = boot::renderHealth(
        boot::HealthReport{}, boot::BuildInfo{}, *sections);
    EXPECT_NE(
        card.find(R"("radio_slides":{"memory":"psram","shown":0,)"),
        std::string::npos);
}
