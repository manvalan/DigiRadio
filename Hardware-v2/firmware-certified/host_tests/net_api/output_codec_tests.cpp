// uses-cert: stamp-file GOLD 184A-7EA4-3D23-0D87
/// @file
/// The contract of /api/audio/output/<id>.

#include <gtest/gtest.h>

#include <string>

#include "api/output_codec.hpp"
#include "fake_outputs.hpp"
#include "output_codec_test_constants.hpp"

namespace {

/// A PUT with that many stages that pass through.
// uses-cert: stamp GOLD 8A29-6739-8985-C803
std::string stagesPut(std::size_t count)
{
    std::string body{api_test::kListStart};
    for (std::size_t at = 0; at < count; ++at) {
        body.append(at == 0 ? "" : ",").append(api_test::kPassStage);
    }
    return body.append(api_test::kListEnd);
}

/// Every stage of the longest output fits and one more does not.
// uses-cert: stamp GOLD B6AC-E42C-5D49-00B7
void expectStages(dsp::MixerOutput output)
{
    const std::size_t stages = dsp::correctionStages(output).value();
    EXPECT_TRUE(api::parseOutputChange(output, stagesPut(stages)));
    const auto more =
        api::parseOutputChange(output, stagesPut(stages + 1));
    ASSERT_FALSE(more);
    EXPECT_EQ(more.error(),
              api::BodyFailure{api::SoundRefusal::TooManyStages});
}

// uses-cert: stamp GOLD 9202-DFF5-8571-10C3
TEST(OutputCodec, ShowsTheFactoryOpticalOutput)
{
    const api_test::FakeOutputs fake;
    EXPECT_EQ(api::serializeOutput(fake.view(dsp::MixerOutput::Toslink)),
              api_test::kFactoryOpticalBody);
}

// uses-cert: stamp GOLD EE98-F030-4FED-D6B4
TEST(OutputCodec, ShowsEightStagesAndNoDelayForTheSpeaker)
{
    const api_test::FakeOutputs fake;
    EXPECT_EQ(
        api::serializeOutput(fake.view(dsp::MixerOutput::BtSpeaker)),
        api_test::kFactorySpeakerBody);
}

// uses-cert: stamp GOLD 9253-EE93-D6BD-A6A8
TEST(OutputCodec, ShowsAStageAndADelay)
{
    const api_test::FakeOutputs fake;
    auto view = fake.view(dsp::MixerOutput::Toslink);
    view.power = dsp::mixer::OutputPower::On;
    view.correction.front() = api_test::kGivenStage;
    view.delay = api_test::kGivenDelay;
    EXPECT_EQ(api::serializeOutput(view), api_test::kBusyOpticalBody);
}

// uses-cert: stamp GOLD 4F0C-1347-949A-7343
TEST(OutputCodec, ReadsEveryMemberWithItsWordsAndNumbers)
{
    const auto read = api::parseOutputChange(dsp::MixerOutput::Toslink,
                                             api_test::kEveryOutputPut);
    ASSERT_TRUE(read);
    EXPECT_EQ(read->power, dsp::mixer::OutputPower::On);
    ASSERT_TRUE(read->correction);
    const auto first = read->correction->words.stage(
        dsp::CorrectionStageIndex::fixed(0));
    EXPECT_EQ(*first, *dsp::importCoeffs(api_test::kGivenStage));
    EXPECT_EQ(read->correction->imported.front().a1,
              api_test::kGivenStage.a1);
    ASSERT_TRUE(read->delay);
    EXPECT_EQ(read->delay->samples(),
        dsp::ToslinkDelay::make(api_test::kGivenDelay)->samples());
}

// uses-cert: stamp GOLD 14EA-0FFB-1EFB-27E2
TEST(OutputCodec, AnEmptyListFlattensAndOnlyThat)
{
    const auto read = api::parseOutputChange(dsp::MixerOutput::Esp32,
                                             api_test::kFlatPut);
    ASSERT_TRUE(read);
    EXPECT_FALSE(read->power);
    EXPECT_FALSE(read->delay);
    EXPECT_EQ(read->correction->words,
              dsp::SpeakerCorrection::flat(dsp::MixerOutput::Esp32));
}

// uses-cert: stamp GOLD B297-1EC3-AC47-BA0E
TEST(OutputCodec, TakesTheEndsOfTheDelayAndASpeakerSaidOn)
{
    const auto optical = dsp::MixerOutput::Toslink;
    EXPECT_TRUE(
        api::parseOutputChange(optical, api_test::kShortDelayPut));
    EXPECT_TRUE(
        api::parseOutputChange(optical, api_test::kLongDelayPut));
    EXPECT_TRUE(api::parseOutputChange(dsp::MixerOutput::BtSpeaker,
                                       api_test::kSpeakerOnPut));
}

// uses-cert: stamp GOLD B681-7AED-FD96-BFA5
TEST(OutputCodec, TakesAsManyStagesAsTheOutputHas)
{
    expectStages(dsp::MixerOutput::BtSpeaker);
    expectStages(dsp::MixerOutput::Toslink);
    expectStages(dsp::MixerOutput::Esp32);
}

// uses-cert: stamp GOLD 2C7D-8B7F-D884-CF1A
TEST(OutputCodec, RefusesWithItsName)
{
    for (const auto& [output, body, refusal] : api_test::kRefusedOutputs) {
        const auto read = api::parseOutputChange(output, body);
        ASSERT_FALSE(read) << body;
        EXPECT_EQ(read.error(), api::BodyFailure{refusal}) << body;
    }
}

// uses-cert: stamp GOLD E520-3A6B-28F2-5E82
TEST(OutputCodec, RefusesAMalformedBody)
{
    for (const auto& [output, body, error] : api_test::kMalformedOutputs) {
        const auto read = api::parseOutputChange(output, body);
        ASSERT_FALSE(read) << body;
        EXPECT_EQ(read.error(), api::BodyFailure{error}) << body;
    }
}

// uses-cert: stamp GOLD 6190-AE88-A289-5B07
TEST(OutputCodec, TheChangeReachesThePortAsItIs)
{
    api_test::FakeOutputs fake;
    const auto read = api::parseOutputChange(dsp::MixerOutput::Toslink,
                                             api_test::kEveryOutputPut);
    ASSERT_TRUE(read);
    EXPECT_TRUE(fake.apply(dsp::MixerOutput::Toslink, *read));
    EXPECT_EQ(fake.change->correction->words, read->correction->words);
    EXPECT_EQ(fake.record.commands, 1);
}

}  // namespace
