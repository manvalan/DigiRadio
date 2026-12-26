// uses-cert: stamp-file GOLD A8D6-9341-A039-C025
/// @file
/// The contract of /api/audio/eq.

#include <gtest/gtest.h>

#include <string>
#include <variant>

#include "api/equalizer_codec.hpp"
#include "equalizer_codec_test_constants.hpp"
#include "fake_equalizer.hpp"

namespace {

/// A whole body around the factory list.
// uses-cert: stamp GOLD 107D-C43E-E0EA-BD1D
std::string whole(std::string_view head, std::string_view tail)
{
    return std::string{head}
        .append(api_test::kFactoryPresetList)
        .append(tail);
}

/// The good curve with one piece of it replaced.
// uses-cert: stamp GOLD 35C4-8A94-4EE8-8434
std::string spoiled(const api_test::Spoiled& change)
{
    std::string body{api_test::kOwnCurvePut};
    const auto at = body.find(change.first);
    EXPECT_NE(at, std::string::npos) << change.first;
    return body.replace(at, change.first.size(), change.second);
}

/// The curve of the good PUT.
// uses-cert: stamp GOLD 2436-297D-C7A8-E963
dsp::EqCurve ownCurve()
{
    const auto read =
        api::parseEqualizerChoice(api_test::kOwnCurvePut);
    EXPECT_TRUE(read);
    return std::get<dsp::EqCurve>(*read);
}

/// The view with a curve of its own and two saved names.
// uses-cert: stamp GOLD 2A25-EF7E-A92E-DD12
api::EqualizerView ownView()
{
    api::EqualizerView view{std::nullopt, ownCurve(),
        dsp::mixer::EqBoost::fixed(api_test::kOwnBoost), {}};
    view.user.front() = *dsp::PresetName::make(api_test::kFirstName);
    view.user.back() = *dsp::PresetName::make(api_test::kLastName);
    return view;
}

// uses-cert: stamp GOLD 819B-964B-6776-F16A
TEST(EqualizerCodec, ShowsTheFactoryState)
{
    const api_test::FakeEqualizer fake;
    EXPECT_EQ(api::serializeEqualizer(fake.view()),
              whole(api_test::kFactoryEqHead,
                    api_test::kFactoryEqTail));
}

// uses-cert: stamp GOLD 221B-E234-D8D3-E4E2
TEST(EqualizerCodec, ShowsACurveOfItsOwnAndTheSavedNames)
{
    EXPECT_EQ(api::serializeEqualizer(ownView()),
              whole(api_test::kOwnEqHead, api_test::kOwnEqTail));
}

// uses-cert: stamp GOLD 768C-CAE0-90AE-395B
TEST(EqualizerCodec, SaysWhichUserPresetPlays)
{
    auto view = ownView();
    view.active = dsp::UserPresetSlot::fixed(api_test::kLastSlot);
    EXPECT_NE(api::serializeEqualizer(view).find(api_test::kUserActive),
              std::string::npos);
}

// uses-cert: stamp GOLD 0DFF-3066-8BD3-D987
TEST(EqualizerCodec, ReadsAPresetToPlay)
{
    const auto factory =
        api::parseEqualizerChoice(api_test::kPresetPuts.front());
    ASSERT_TRUE(factory);
    EXPECT_EQ(std::get<dsp::PresetId>(*factory),
              dsp::PresetId{dsp::FactoryPreset::LargeHall});
    const auto user =
        api::parseEqualizerChoice(api_test::kPresetPuts.back());
    ASSERT_TRUE(user);
    EXPECT_EQ(std::get<dsp::PresetId>(*user), dsp::PresetId{
        dsp::UserPresetSlot::fixed(api_test::kLastSlot)});
}

// uses-cert: stamp GOLD B2F1-C854-5A23-ABEA
TEST(EqualizerCodec, ReadsTheTenBandsAsTheyAreShown)
{
    const auto shown = api::serializeEqualizer(ownView());
    EXPECT_EQ(shown, whole(api_test::kOwnEqHead, api_test::kOwnEqTail));
}

// uses-cert: stamp GOLD 4A36-4EF2-6ADF-1B6E
TEST(EqualizerCodec, OneBandOutOfRangeRefusesTheWholeCurve)
{
    for (const auto& change : api_test::kOutOfRangeBands) {
        const auto read = api::parseEqualizerChoice(spoiled(change));
        ASSERT_FALSE(read) << change.second;
        EXPECT_EQ(read.error(),
                  api::BodyFailure{api::SoundRefusal::OutOfRange});
    }
}

// uses-cert: stamp GOLD 4020-A777-605D-25B6
TEST(EqualizerCodec, RefusesAMalformedBand)
{
    std::size_t at = 0;
    for (const auto& change : api_test::kMalformedBands) {
        const auto read = api::parseEqualizerChoice(spoiled(change));
        ASSERT_FALSE(read) << change.second;
        EXPECT_EQ(read.error(), api::BodyFailure{
            api_test::kMalformedBandErrors[at++]}) << change.first;
    }
}

// uses-cert: stamp GOLD 0FCB-2BC5-A346-BB7C
TEST(EqualizerCodec, RefusesAPresetThatIsNotThereAndAMalformedBody)
{
    for (const auto& [body, refusal] : api_test::kRefusedChoices) {
        const auto read = api::parseEqualizerChoice(body);
        ASSERT_FALSE(read) << body;
        EXPECT_EQ(read.error(), api::BodyFailure{refusal}) << body;
    }
    for (const auto& [body, error] : api_test::kMalformedChoices) {
        const auto read = api::parseEqualizerChoice(body);
        ASSERT_FALSE(read) << body;
        EXPECT_EQ(read.error(), api::BodyFailure{error}) << body;
    }
}

// uses-cert: stamp GOLD 8D98-46B4-743D-553E
TEST(EqualizerCodec, ReadsASaveWithTheShortestAndTheLongestName)
{
    const auto shortest = api::parseEqualizerSave(api_test::kShortSave);
    const auto longest = api::parseEqualizerSave(api_test::kLongSave);
    ASSERT_TRUE(shortest);
    ASSERT_TRUE(longest);
    EXPECT_EQ(shortest->slot.value(), api_test::kLastSlot);
    EXPECT_EQ(shortest->name.view(), api_test::kShortName);
    EXPECT_EQ(longest->name.view(), api_test::kLongName);
}

// uses-cert: stamp GOLD 1C50-E070-EB61-6444
TEST(EqualizerCodec, RefusesASaveWithItsName)
{
    for (const auto& [body, refusal] : api_test::kRefusedSaves) {
        const auto read = api::parseEqualizerSave(body);
        ASSERT_FALSE(read) << body;
        EXPECT_EQ(read.error(), api::BodyFailure{refusal}) << body;
    }
    for (const auto& [body, error] : api_test::kMalformedSaves) {
        const auto read = api::parseEqualizerSave(body);
        ASSERT_FALSE(read) << body;
        EXPECT_EQ(read.error(), api::BodyFailure{error}) << body;
    }
}

// uses-cert: stamp GOLD CA8F-DA7D-DB88-5411
TEST(EqualizerCodec, ReadsTheSlotToDelete)
{
    const auto slot = api::parseEqualizerSlot(api_test::kSlotBody);
    ASSERT_TRUE(slot);
    EXPECT_EQ(slot->value(), api_test::kLastSlot);
    for (const auto& [body, refusal] : api_test::kRefusedSlots) {
        const auto read = api::parseEqualizerSlot(body);
        ASSERT_FALSE(read) << body;
        EXPECT_EQ(read.error(), api::BodyFailure{refusal}) << body;
    }
}

// uses-cert: stamp GOLD 9C6D-48F8-974A-03DD
TEST(EqualizerCodec, TheCommandsReachThePortAsTheyAre)
{
    api_test::FakeEqualizer fake;
    const auto save = api::parseEqualizerSave(api_test::kShortSave);
    ASSERT_TRUE(save);
    EXPECT_TRUE(fake.save(save->slot, save->name));
    EXPECT_TRUE(fake.shape(ownCurve()));
    EXPECT_TRUE(fake.clear(save->slot));
    EXPECT_EQ(fake.name, save->name);
    EXPECT_EQ(fake.shaped, ownCurve());
    EXPECT_EQ(fake.cleared, fake.saved);
}

}  // namespace
