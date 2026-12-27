// uses-cert: stamp-file GOLD CC1A-04A3-A2AF-AC7D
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

/// The radio scene playing with that input kept closed.
// uses-cert: stamp GOLD C962-5805-3794-8307
dsp::PlayingSound withholding(dsp::MixerInput input)
{
    const mixer::SceneId radio{mixer::FactoryScene::Radio};
    dsp::PlayingSound playing{
        mixer::factoryScene(mixer::FactoryScene::Radio), radio,
        dsp::MixerInput::Radio,
        dsp::factoryCurve(dsp::FactoryPreset::Neutral),
        dsp::PresetId{dsp::FactoryPreset::Neutral},
        {mixer::OutputPower::Off}};
    playing.withheld = dsp::WithheldInput{input, dsp::ActiveScene{radio}};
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
// uses-cert: stamp GOLD 0087-2D1F-336B-6BD2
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
        snapshot.publishSound(withholding(input));
        const auto value = boot_test::textOf(section.renderValue());
        EXPECT_EQ(value, expected);
        EXPECT_LE(value.value_or("").size(), kDspSectionBytes);
    }
}

}  // namespace
}  // namespace dsp_ports
