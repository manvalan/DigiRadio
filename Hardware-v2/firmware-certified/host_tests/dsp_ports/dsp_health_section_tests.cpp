// uses-cert: stamp-file GOLD E69C-E330-1676-8BC3
/// @file
/// Tests of the "dsp" member of the health card.

#include <gtest/gtest.h>

#include <string>

#include "../section_text.hpp"
#include "dsp/eq_preset.hpp"
#include "dsp/factory_presets.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp_ports/dsp_health_constants.hpp"
#include "dsp_ports/dsp_health_section.hpp"

namespace dsp_ports {
namespace {

namespace mixer = dsp::mixer;

/// The radio scene playing with that held back by the start.
// uses-cert: stamp GOLD DCD8-D6ED-29F7-2E64
dsp::PlayingSound holding(const dsp::StartHold& hold)
{
    const mixer::SceneId radio{mixer::FactoryScene::Radio};
    dsp::PlayingSound playing{
        mixer::factoryScene(mixer::FactoryScene::Radio), radio,
        dsp::MixerInput::Radio,
        dsp::factoryCurve(dsp::FactoryPreset::Neutral),
        dsp::PresetId{dsp::FactoryPreset::Neutral},
        {mixer::OutputPower::Off}};
    playing.withheld = dsp::Withheld{hold, dsp::ActiveScene{radio}};
    return playing;
}

// uses-cert: stamp GOLD F6B6-C767-DDBE-2364
TEST(DspHealthSection, IsNamedDspAndEmptyBeforeThereIsASound)
{
    const dsp::AudioSnapshot snapshot;
    DspHealthSection section;
    EXPECT_EQ(section.name().text(), "dsp");
    EXPECT_EQ(boot_test::textOf(section.renderValue()), "{}");
    section.bind(snapshot);
    EXPECT_EQ(boot_test::textOf(section.renderValue()), "{}");
}

/// The longest input name is the worst case of the member.
// uses-cert: stamp GOLD 3CCC-F5F1-5300-FE57
TEST(DspHealthSection, NamesEveryInputWithinItsShare)
{
    dsp::AudioSnapshot snapshot;
    DspHealthSection section;
    section.bind(snapshot);
    for (const auto& [input, expected] :
         {std::pair{dsp::MixerInput::Radio,
                    R"({"withheld_input":"radio"})"},
          std::pair{dsp::MixerInput::Bluetooth,
                    R"({"withheld_input":"bluetooth"})"},
          std::pair{dsp::MixerInput::Esp32,
                    R"({"withheld_input":"esp32"})"}}) {
        snapshot.publishSound(holding(input));
        const auto value = boot_test::textOf(section.renderValue());
        EXPECT_EQ(value, expected);
        EXPECT_LE(value.value_or("").size(), kDspSectionBytes);
    }
}

/// A scene refused for another reason is said as such, with no input.
// uses-cert: stamp GOLD 8C89-FDE0-A098-C1E5
TEST(DspHealthSection, SaysARefusedSceneWithoutNamingAnInput)
{
    dsp::AudioSnapshot snapshot;
    DspHealthSection section;
    section.bind(snapshot);
    snapshot.publishSound(holding(dsp::SceneRefused{}));
    const auto value = boot_test::textOf(section.renderValue());
    EXPECT_EQ(value, R"({"start":"scene_refused"})");
    EXPECT_LE(value.value_or("").size(), kDspSectionBytes);
}

}  // namespace
}  // namespace dsp_ports
