// uses-cert: stamp-file GOLD 3514-3AFC-A22E-219B
/// @file
/// The requests and answers of the following and of the signal.

#include <gtest/gtest.h>

#include <array>

#include "api/follow_codec.hpp"
#include "radio_test_constants.hpp"

namespace {

using api::ApiError;
using core::Delay;
using core::Frequency;
using core::kHz;

/// A refused settings body and why.
// uses-cert: stamp GOLD F7B7-F1DB-2C2F-6EFE
struct BadSettings {
    const char* body;
    ApiError error;
};

constexpr auto kBadSettings = std::to_array<BadSettings>({
    {"", ApiError::InvalidJson},
    {"{}", ApiError::MissingField},
    {R"({"other":1})", ApiError::MissingField},
    {R"({"enabled":1})", ApiError::InvalidJson},
    {R"({"dab_return_min":121})", ApiError::InvalidJson},
    {R"({"dab_return_min":-1})", ApiError::InvalidJson},
    {R"({"enabled":true,"dab_return_min":"5"})", ApiError::InvalidJson},
});

// uses-cert: stamp GOLD 654A-260B-AC55-48CD
api::DabReturnState returnState()
{
    return {api::DabReturnInterval::fixed(
                Delay<svc::minute>{api_test::kReturnMinutes}),
            api::FmFallback::OnFm, api_test::kReturns};
}

}  // namespace

// uses-cert: stamp GOLD 8D45-A8C3-EF0D-81A8
TEST(FollowCodec, EachSettingIsReadOnItsOwn)
{
    const auto follow = api::parseAfSettings(R"({"enabled":false})");
    const auto back = api::parseAfSettings(R"({"dab_return_min":120})");

    ASSERT_TRUE(follow.has_value());
    ASSERT_TRUE(back.has_value());
    EXPECT_EQ(follow->follow, api::AfFollow::Disabled);
    EXPECT_FALSE(follow->dabReturn.has_value());
    EXPECT_FALSE(back->follow.has_value());
    ASSERT_TRUE(back->dabReturn.has_value());
    EXPECT_EQ(back->dabReturn->value().value(), api_test::kLongestReturn);
}

// uses-cert: stamp GOLD D243-5146-C45C-D820
TEST(FollowCodec, BadSettingsAreRefused)
{
    for (const BadSettings& bad : kBadSettings) {
        const auto read = api::parseAfSettings(bad.body);

        ASSERT_FALSE(read.has_value()) << bad.body;
        EXPECT_EQ(read.error(), bad.error) << bad.body;
    }
}

// uses-cert: stamp GOLD 9F61-1B87-ED4A-8AF2
TEST(FollowCodec, TheCountersAreWrittenAsTheLegacyFirmware)
{
    const api::AfStatsView stats{
        api::AfFollow::Enabled,
        {api_test::kHunts, api_test::kSwitches},
        api::AfHop{Frequency<kHz>{api_test::kStationKhz},
                   Frequency<kHz>{api_test::kAlternateKhz}},
        {api_test::kDabHunts, 0},
        returnState()};

    EXPECT_EQ(api::serializeAfStats(stats),
              R"({"enabled":true,"hunts":9,"switches":4,)"
              R"("last_from_khz":98400,"last_to_khz":101500,)"
              R"("dab_hunts":3,"dab_switches":0,"dab_return_min":15,)"
              R"("on_fm_fallback":true,"dab_returns":5})");
}

// uses-cert: stamp GOLD 01E7-6F33-B27A-21B6
TEST(FollowCodec, NoChangeYetMeansNoLastFrequencies)
{
    EXPECT_EQ(api::serializeAfStats(api::AfStatsView{}),
              R"({"enabled":false,"hunts":0,"switches":0,"dab_hunts":0,)"
              R"("dab_switches":0,"dab_return_min":0,)"
              R"("on_fm_fallback":false,"dab_returns":0})");
}

// uses-cert: stamp GOLD C994-5F75-67AE-004C
TEST(FollowCodec, AnFmSignalIsWrittenWithoutTheDabMeasures)
{
    const api::SignalQualityView signal{
        api::TunerBand::Fm,
        api::SignalLock::Locked,
        {core::Level<core::dBuV>{api_test::kStationRssi},
         core::Level<core::dB>{api_test::kStationSnr}},
        {},
        {core::Ratio<core::percent>{api_test::kScore},
         api::SignalGrade::Excellent}};

    EXPECT_EQ(api::serializeSignalQuality(signal),
              R"({"band":"fm","locked":true,"level_dbuv":34,"snr_db":21,)"
              R"("quality":80,"grade":"excellent",)"
              R"("antcap":null,"ms_since_tune":null})");
}

// uses-cert: stamp GOLD FB7C-D7EF-8D66-4C20
TEST(FollowCodec, ADabSignalCarriesItsErrors)
{
    api::SignalQualityView signal{.band = api::TunerBand::Dab};
    signal.dab = {core::Ratio<core::percent>{api_test::kScore},
                  api_test::kFibErrors, api::FicState::Unreadable};

    EXPECT_EQ(api::serializeSignalQuality(signal),
              R"({"band":"dab","locked":false,"fic_quality":80,)"
              R"("fib_errors":6,"fic_errors":true,"quality":0,)"
              R"("grade":"none","antcap":null,"ms_since_tune":null})");
}

// uses-cert: stamp GOLD F4D5-325D-80FB-CF32
TEST(FollowCodec, EveryGradeHasItsLegacyWord)
{
    constexpr std::array words{"none", "poor", "fair", "good", "excellent"};
    for (std::size_t grade = 0; grade < words.size(); ++grade) {
        api::SignalQualityView signal;
        signal.score.grade = static_cast<api::SignalGrade>(grade);

        const std::string body = api::serializeSignalQuality(signal);

        EXPECT_NE(body.find(words[grade]), std::string::npos) << body;
    }
}

/// R10: the last tune with the capacitor the chip chose, and its age.
// uses-cert: stamp GOLD 13D8-2537-C360-7FE6
TEST(FollowCodec, AnAutomaticTuneIsWrittenAsAuto)
{
    api::SignalQualityView signal;
    signal.tune = api::LastTune{
        .since = core::Delay<core::ms>{api_test::kTuneAgeMs}};

    EXPECT_EQ(api::serializeSignalQuality(signal),
              R"({"band":"fm","locked":false,"quality":0,"grade":"none",)"
              R"("antcap":"auto","ms_since_tune":4500})");
}

/// R10: a forced capacitor is written as its step.
// uses-cert: stamp GOLD 6D66-E5F5-97EE-A98B
TEST(FollowCodec, AForcedCapacitorIsWrittenAsItsStep)
{
    api::SignalQualityView signal;
    signal.tune = api::LastTune{.antcap = api_test::kCap};

    EXPECT_EQ(api::serializeSignalQuality(signal),
              R"({"band":"fm","locked":false,"quality":0,"grade":"none",)"
              R"("antcap":37,"ms_since_tune":0})");
}
