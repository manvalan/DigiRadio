// uses-cert: stamp-file GOLD FE05-D587-FAEA-6E6E
/// @file
/// Host tests of the "radio" section of the health card.

#include <gtest/gtest.h>

#include <array>
#include <limits>

#include "boot/health_render.hpp"
#include "boot/health_sections.hpp"
#include "fake_radio_health_source.hpp"
#include "health_test_constants.hpp"
#include "radio_health/radio_health_section.hpp"
#include "../section_text.hpp"

namespace {

/// A powered radio whose FM firmware runs.
// uses-cert: stamp GOLD 2603-CBA7-CF98-5949
radio::RadioHealth bootedFmRadio()
{
    radio::RadioHealth health{};
    health.analog = true;
    health.chip = radio::RadioBoot{radio::RadioBand::Fm, true,
                                   radio_test::kSampleBootMs};
    return health;
}

/// A DAB measure with every number at the widest text it can have.
// uses-cert: stamp GOLD C1F8-1A4F-9126-AC05
radio::DabSignal widestDab()
{
    using Level = std::numeric_limits<std::int8_t>;
    using Byte = std::numeric_limits<std::uint8_t>;
    using Count = std::numeric_limits<std::uint16_t>;
    return radio::DabSignal{
        .levels = {Level::min(), Level::min(), Byte::max()},
        .fic = {Byte::max(), Count::max(), true},
        .lock = {true, true, radio_test::kSampleDabIndex}};
}

// uses-cert: stamp GOLD DA67-4F0F-767D-0AE6
TEST(RadioHealthSection, isTheRadioMember)
{
    const radio_test::FakeRadioHealthSource radio;
    const radio_health::RadioHealthSection section(radio);
    EXPECT_EQ(section.name().text(), "radio");
}

// uses-cert: stamp GOLD EF6A-1F4A-C644-4C1F
TEST(RadioHealthSection, rendersARadioThatIsNotBooted)
{
    radio_test::FakeRadioHealthSource radio;
    const radio_health::RadioHealthSection section(radio);
    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"analog":false})");
    radio.value.analog = true;
    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"analog":true,"band":"none","booted":false,"boot_ms":0})");
}

// uses-cert: stamp GOLD D8CE-B34D-0E02-5B6D
TEST(RadioHealthSection, rendersABootedRadio)
{
    radio_test::FakeRadioHealthSource radio;
    radio.value = bootedFmRadio();
    const radio_health::RadioHealthSection section(radio);
    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"analog":true,"band":"fm","booted":true,"boot_ms":260})");
}

// uses-cert: stamp GOLD C0DB-52FD-1644-C6B4
TEST(RadioHealthSection, rendersTheErrorOfTheRadio)
{
    radio_test::FakeRadioHealthSource radio;
    radio.value.analog = true;
    radio.value.lastError = radio::RadioError::ImageCorrupt;
    const radio_health::RadioHealthSection section(radio);
    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"analog":true,"band":"none","booted":false,"boot_ms":0,)"
              R"("error":"image_corrupt"})");
}

// uses-cert: stamp GOLD BD69-D90D-7EBD-B94F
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

// uses-cert: stamp GOLD E80B-1571-C0BC-5F33
TEST(RadioHealthSection, fitsTheLimitAtItsLongest)
{
    radio_test::FakeRadioHealthSource radio;
    radio.value = bootedFmRadio();
    radio.value.chip.band = radio::RadioBand::Dab;
    radio.value.chip.durationMs =
        std::numeric_limits<std::uint32_t>::max();
    radio.value.dab = widestDab();
    radio.value.lastError = radio::RadioError::CommandRejected;
    const radio_health::RadioHealthSection section(radio);
    const auto value = section.renderValue();
    ASSERT_TRUE(value.has_value());
    EXPECT_LE(value->text().size(), boot::kMaxHealthSectionBytes);
}

}  // namespace
