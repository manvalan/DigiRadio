// uses-cert: stamp-file GOLD DD45-6057-D9BA-D2AF
/// @file
/// The names of the refusals of the v6 sound routes.

#include <gtest/gtest.h>

#include "api/sound_refusals.hpp"
#include "fake_equalizer.hpp"
#include "fake_outputs.hpp"
#include "fake_scene_mixer.hpp"
#include "sound_refusals_test_constants.hpp"

namespace {

// uses-cert: stamp GOLD E94C-8D27-5DC1-9276
TEST(SoundRefusals, EveryRefusalHasItsName)
{
    for (const auto& [refusal, name] : api_test::kNamedRefusals) {
        EXPECT_EQ(api::nameOf(refusal), name);
    }
}

// uses-cert: stamp GOLD F173-3054-D957-8C50
TEST(SoundPorts, ARefusingFakeAnswersItAndCountsTheCommand)
{
    api_test::FakeSceneMixer mixer;
    mixer.record.refusal = api::SoundRefusal::AnalogOff;
    const auto answered = mixer.recall(dsp::mixer::FactoryScene::Bluetooth);
    ASSERT_FALSE(answered);
    EXPECT_EQ(answered.error(), api::SoundRefusal::AnalogOff);
    EXPECT_EQ(mixer.record.commands, 1);
}

// uses-cert: stamp GOLD 669A-9AF9-D1E9-C4FC
TEST(SoundPorts, TheOtherFakesRecordToo)
{
    api_test::FakeEqualizer eq;
    api_test::FakeOutputs outputs;
    EXPECT_TRUE(eq.recall(dsp::FactoryPreset::Rock));
    EXPECT_TRUE(outputs.apply(dsp::MixerOutput::Toslink, {}));
    EXPECT_EQ(eq.record.commands, 1);
    EXPECT_EQ(outputs.output, dsp::MixerOutput::Toslink);
}

}  // namespace
