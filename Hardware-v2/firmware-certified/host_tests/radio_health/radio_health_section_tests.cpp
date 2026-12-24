// uses-cert: stamp-file GOLD 0125-A92A-54D3-4FF4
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
// uses-cert: stamp GOLD C0F3-07E4-9A6F-F719
radio::RadioHealth bootedFmRadio()
{
    radio::RadioHealth health{};
    health.analog = radio::AnalogSupply::On;
    health.chip = radio::RadioBoot{radio::Band::Fm, radio::ChipRun::Booted,
                                   radio_test::kSampleBootTime};
    return health;
}

/// A DAB measure with every number at the widest text it can have.
// uses-cert: stamp GOLD 5E6E-3DFE-F991-E71D
radio::DabSignal widestDab()
{
    using Level = std::numeric_limits<std::int8_t>;
    using Byte = std::numeric_limits<std::uint8_t>;
    using Count = std::numeric_limits<std::uint16_t>;
    return radio::DabSignal{
        .levels = {Level::min(),
                   core::Level<core::dB>{Level::min()},
                   core::Level<core::dB>{Byte::max()}},
        .fic = {core::Ratio<core::percent>{Byte::max()}, Count::max(),
                true},
        .lock = {radio::Acquisition::Acquired,
                 radio::SignalValidity::Valid, radio_test::kSampleDabIndex}};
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

// uses-cert: stamp GOLD 4C2A-D2DE-F38C-ABFB
TEST(RadioHealthSection, fitsTheLimitAtItsLongest)
{
    radio_test::FakeRadioHealthSource radio;
    radio.value = bootedFmRadio();
    radio.value.chip.band = radio::Band::Dab;
    radio.value.chip.duration = core::Delay<core::ms>{
        std::numeric_limits<std::uint32_t>::max()};
    radio.value.dab = widestDab();
    radio.value.lastError = radio::RadioError::CommandRejected;
    const radio_health::RadioHealthSection section(radio);
    const auto value = section.renderValue();
    ASSERT_TRUE(value.has_value());
    EXPECT_LE(value->text().size(), boot::kMaxHealthSectionBytes);
}

}  // namespace
