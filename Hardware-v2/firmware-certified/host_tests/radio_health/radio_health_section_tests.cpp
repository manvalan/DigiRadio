// uses-cert: stamp-file GOLD 91F9-23F9-BD39-627A
/// @file
/// Host tests of the "radio" section of the health card.

#include <gtest/gtest.h>

#include <array>
#include <string_view>

#include "boot/health_render.hpp"
#include "boot/health_sections.hpp"
#include "fake_radio_health_source.hpp"
#include "health_test_constants.hpp"
#include "longest_radio_health.hpp"
#include "radio_health/radio_health_section.hpp"
#include "radio_health/store_member_constants.hpp"
#include "radio_health/xtal_member_constants.hpp"
#include "../section_text.hpp"

namespace {

/// A powered radio whose FM firmware runs.
// uses-cert: stamp GOLD C0F3-07E4-9A6F-F719
radio::RadioHealth bootedFmRadio()
{
    radio::RadioHealth health{};
    health.analog = radio::AnalogSupply::On;
    health.chip = radio::RadioBoot{radio::Band::Fm, radio::ChipRun::Booted,
                                   radio_test::kSampleBootTime};
    return health;
}

// uses-cert: stamp GOLD A8C7-4275-5930-2AA8
TEST(RadioHealthSection, isTheRadioMember)
{
    const radio_test::FakeRadioHealthSource radio;
    const radio_health::RadioHealthSection section(radio);
    EXPECT_EQ(section.name().text(), "radio");
}

// uses-cert: stamp GOLD E616-F12C-A175-9287
TEST(RadioHealthSection, rendersARadioThatIsNotBooted)
{
    radio_test::FakeRadioHealthSource radio;
    const radio_health::RadioHealthSection section(radio);
    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"analog":false})");
    radio.value.analog = radio::AnalogSupply::On;
    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"analog":true,"band":"none","booted":false,"boot_ms":0})");
}

// uses-cert: stamp GOLD 6497-695A-EE0D-81A9
TEST(RadioHealthSection, rendersABootedRadio)
{
    radio_test::FakeRadioHealthSource radio;
    radio.value = bootedFmRadio();
    const radio_health::RadioHealthSection section(radio);
    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"analog":true,"band":"fm","booted":true,"boot_ms":260})");
}

// uses-cert: stamp GOLD 18FA-9761-917B-8997
TEST(RadioHealthSection, rendersTheErrorOfTheRadio)
{
    radio_test::FakeRadioHealthSource radio;
    radio.value.analog = radio::AnalogSupply::On;
    radio.value.lastError = radio::RadioError::ImageCorrupt;
    const radio_health::RadioHealthSection section(radio);
    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"analog":true,"band":"none","booted":false,"boot_ms":0,)"
              R"("error":"image_corrupt"})");
}

// uses-cert: stamp GOLD 3F24-3922-0298-058E
TEST(RadioHealthSection, isWrittenInTheCard)
{
    const radio_test::FakeRadioHealthSource radio;
    const radio_health::RadioHealthSection section(radio);
    const std::array<const boot::IHealthSection*, 1> list{&section};
    const auto sections = boot::HealthSections::create(list);
    ASSERT_TRUE(sections.has_value());
    const std::string card = boot::renderHealth(
        boot::HealthReport{}, boot::BuildInfo{}, *sections);
    EXPECT_NE(card.find(R"("radio":{"analog":false})"), std::string::npos);
}

/// The whole radio object, with every value that stays in it at its
/// longest (a DAB error, the crystal), is a value of the section: over the
/// limit it would be null. The store, at its longest too, is not in it.
// uses-cert: stamp GOLD A391-8C80-649D-3ACE
TEST(RadioHealthSection, fitsTheLimitAtItsLongest)
{
    radio_test::FakeRadioHealthSource radio;
    radio.value = radio_health_test::longestRadio();
    const radio_health::RadioHealthSection section(radio);
    const auto value = section.renderValue();
    ASSERT_TRUE(value.has_value());
    EXPECT_LE(value->text().size(), boot::kMaxHealthSectionBytes);
    EXPECT_EQ(value->text().find(radio_health::kStoreField),
              std::string_view::npos);
    EXPECT_NE(value->text().find(radio_health::kXtalField),
              std::string_view::npos);
}

}  // namespace
