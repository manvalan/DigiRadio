// uses-cert: stamp-file GOLD 4F39-1B70-7E77-E224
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
// uses-cert: stamp GOLD E522-3475-619C-C513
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

// uses-cert: stamp GOLD 104A-EF36-3886-152C
api::DabReturnState returnState()
{
    return {api::DabReturnInterval::fixed(
                Delay<svc::minute>{api_test::kReturnMinutes}),
            api::FmFallback::OnFm, api_test::kReturns};
}

}  // namespace

// uses-cert: stamp GOLD 2B04-E1F1-B362-25E4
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

// uses-cert: stamp GOLD F5F4-6536-FF4C-1EFA
TEST(FollowCodec, BadSettingsAreRefused)
{
    for (const BadSettings& bad : kBadSettings) {
        const auto read = api::parseAfSettings(bad.body);

        ASSERT_FALSE(read.has_value()) << bad.body;
        EXPECT_EQ(read.error(), bad.error) << bad.body;
    }
}

// uses-cert: stamp GOLD 650A-1A01-90EC-C6FC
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

// uses-cert: stamp GOLD BFD6-4A01-CF3D-E3DA
TEST(FollowCodec, NoChangeYetMeansNoLastFrequencies)
{
    EXPECT_EQ(api::serializeAfStats(api::AfStatsView{}),
              R"({"enabled":false,"hunts":0,"switches":0,"dab_hunts":0,)"
              R"("dab_switches":0,"dab_return_min":0,)"
              R"("on_fm_fallback":false,"dab_returns":0})");
}

// uses-cert: stamp GOLD A052-55B5-B798-9E68
TEST(FollowCodec, AnFmSignalIsWrittenWithoutTheDabMeasures)
{
    const api::SignalQualityView signal{
        api::TunerBand::Fm,
        api::SignalLock::Locked,
        core::Level<core::dBuV>{api_test::kStationRssi},
        core::Level<core::dB>{api_test::kStationSnr},
        {},
        core::Ratio<core::percent>{api_test::kScore},
        api::SignalGrade::Excellent};

    EXPECT_EQ(api::serializeSignalQuality(signal),
              R"({"band":"fm","locked":true,"level_dbuv":34,"snr_db":21,)"
              R"("quality":80,"grade":"excellent"})");
}

// uses-cert: stamp GOLD EE73-A979-3D1B-109E
TEST(FollowCodec, ADabSignalCarriesItsErrors)
{
    api::SignalQualityView signal{.band = api::TunerBand::Dab};
    signal.dab = {core::Ratio<core::percent>{api_test::kScore},
                  api_test::kFibErrors, api::FicState::Unreadable};

    EXPECT_EQ(api::serializeSignalQuality(signal),
              R"({"band":"dab","locked":false,"fic_quality":80,)"
              R"("fib_errors":6,"fic_errors":true,"quality":0,)"
              R"("grade":"none"})");
}

// uses-cert: stamp GOLD 511D-7840-0075-B73E
TEST(FollowCodec, EveryGradeHasItsLegacyWord)
{
    constexpr std::array words{"none", "poor", "fair", "good", "excellent"};
    for (std::size_t grade = 0; grade < words.size(); ++grade) {
        api::SignalQualityView signal;
        signal.grade = static_cast<api::SignalGrade>(grade);

        const std::string body = api::serializeSignalQuality(signal);

        EXPECT_NE(body.find(words[grade]), std::string::npos) << body;
    }
}
