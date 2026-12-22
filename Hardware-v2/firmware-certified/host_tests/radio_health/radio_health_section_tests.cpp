// uses-cert: stamp-file GOLD 080E-B85C-51FF-EB00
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

// uses-cert: stamp GOLD 1960-4935-EF39-4D87
TEST(RadioHealthSection, rendersARadioThatIsNotBooted)
{
    radio_test::FakeRadioHealthSource radio;
    const radio_health::RadioHealthSection section(radio);
    EXPECT_EQ(section.renderValue(), R"({"analog":false})");
    radio.value.analog = true;
    EXPECT_EQ(section.renderValue(),
              R"({"analog":true,"band":"none","booted":false,"boot_ms":0})");
}

// uses-cert: stamp GOLD C1B9-9815-EDEA-1C23
TEST(RadioHealthSection, rendersABootedRadio)
{
    radio_test::FakeRadioHealthSource radio;
    radio.value = bootedFmRadio();
    const radio_health::RadioHealthSection section(radio);
    EXPECT_EQ(section.renderValue(),
              R"({"analog":true,"band":"fm","booted":true,"boot_ms":260})");
}

// uses-cert: stamp GOLD 3916-CC62-D5C2-A9FA
TEST(RadioHealthSection, rendersTheErrorOfTheRadio)
{
    radio_test::FakeRadioHealthSource radio;
    radio.value.analog = true;
    radio.value.lastError = radio::RadioError::ImageCorrupt;
    const radio_health::RadioHealthSection section(radio);
    EXPECT_EQ(section.renderValue(),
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

// uses-cert: stamp GOLD D8C9-A4BB-503D-DA4B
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
    EXPECT_LE(value->size(), boot::kMaxHealthSectionBytes);
}

}  // namespace
