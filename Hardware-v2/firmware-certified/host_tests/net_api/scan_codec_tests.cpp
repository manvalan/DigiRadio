// uses-cert: stamp-file GOLD B6AD-F07A-46A8-63B6
/// @file
/// The requests and the answers of the scans.

#include <gtest/gtest.h>

#include <array>
#include <string>

#include "api/scan_codec.hpp"
#include "radio_test_constants.hpp"

namespace {

using api::ApiError;
using api::TunerBand;
using core::Frequency;
using core::kHz;

/// A refused search body and why.
// uses-cert: stamp GOLD 9B13-EAB7-6EEF-918D
struct BadSearch {
    const char* body;
    ApiError error;
};

constexpr auto kBadSearches = std::to_array<BadSearch>({
    {"", ApiError::InvalidJson},
    {"{}", ApiError::MissingField},
    {R"({"band":""})", ApiError::MissingField},
    {R"({"band":"am"})", ApiError::InvalidJson},
    {R"({"band":"fm","max_steps":0})", ApiError::InvalidJson},
    {R"({"band":"fm","max_steps":256})", ApiError::InvalidJson},
    {R"({"band":"fm","max_steps":"3"})", ApiError::WrongType},
    {R"({"band":"fm","name":3})", ApiError::WrongType},
    {R"({"band":"fm","name":"a\u0001"})", ApiError::InvalidJson},
});

// uses-cert: stamp GOLD DC24-CA86-6C2C-DDD0
api::DabAddress addressOf()
{
    return {api::DabChannelNumber{api_test::kEnsembleIndex},
            api::DabServiceNumber{api_test::kServiceNumber},
            api::DabComponentNumber{api_test::kComponentNumber}};
}

// uses-cert: stamp GOLD A66F-FED1-9D04-0BCD
api::FmStationHit fmHit(const char* name)
{
    return {Frequency<kHz>{api_test::kStationKhz},
            core::Level<core::dBuV>{api_test::kStationRssi},
            core::Level<core::dB>{api_test::kStationSnr}, name};
}

}  // namespace

// uses-cert: stamp GOLD 863B-7BDE-2C7F-C832
TEST(ScanCodec, ASearchTakesTheStepsOfItsBand)
{
    const auto fm = api::parseScanRequest(R"({"band":"fm"})");
    const auto dab = api::parseScanRequest(R"({"band":"dab"})");

    ASSERT_TRUE(fm.has_value());
    ASSERT_TRUE(dab.has_value());
    EXPECT_EQ(fm->maxSteps.value().value(), api_test::kFmSteps);
    EXPECT_EQ(dab->maxSteps.value().value(), api_test::kDabSteps);
    EXPECT_TRUE(fm->name.value().empty());
    EXPECT_EQ(dab->band, TunerBand::Dab);
}

// uses-cert: stamp GOLD 79BF-B1DF-E775-0CEA
TEST(ScanCodec, ASearchReadsItsStepsAndItsNameInLowerCase)
{
    const auto asked = api::parseScanRequest(
        R"({"band":"fm","max_steps":255,"name":"Radio UNO"})");

    ASSERT_TRUE(asked.has_value());
    EXPECT_EQ(asked->maxSteps.value().value(), api_test::kLargestSteps);
    EXPECT_EQ(asked->name.value(), "radio uno");
}

// uses-cert: stamp GOLD 1BB4-DAC5-AF67-F4F9
TEST(ScanCodec, BadSearchBodiesAreRefused)
{
    for (const BadSearch& bad : kBadSearches) {
        const auto asked = api::parseScanRequest(bad.body);

        ASSERT_FALSE(asked.has_value()) << bad.body;
        EXPECT_EQ(asked.error(), bad.error) << bad.body;
    }
}

// uses-cert: stamp GOLD 070F-EFCA-C628-4B87
TEST(ScanCodec, ANameIsTakenUpToItsLimit)
{
    const std::string longest(api_test::kLongestName, 'a');

    EXPECT_TRUE(api::ScanName::make(longest).has_value());
    EXPECT_FALSE(api::ScanName::make(longest + 'a').has_value());
}

// uses-cert: stamp GOLD AAE9-1F73-F6A4-1279
TEST(ScanCodec, ABandScanIsFmUnlessItAsksForDab)
{
    for (const char* body : {"", "{}", R"({"band":"fm"})"}) {
        EXPECT_EQ(api::parseBandScanRequest(body), TunerBand::Fm) << body;
    }
    EXPECT_EQ(api::parseBandScanRequest(R"({"band":"dab"})"),
              TunerBand::Dab);
}

// uses-cert: stamp GOLD CFAB-5903-8AEE-D860
TEST(ScanCodec, AnotherBandOfABandScanIsOutOfRange)
{
    for (const char* body : {R"({"band":"am"})", R"({"band":1})"}) {
        EXPECT_EQ(api::parseBandScanRequest(body).error(),
                  ApiError::OutOfRange) << body;
    }
    EXPECT_EQ(api::parseBandScanRequest("band").error(),
              ApiError::InvalidJson);
}

// uses-cert: stamp GOLD B594-06F4-DF08-A52B
TEST(ScanCodec, AStationFoundInFmIsWrittenAsTheLegacyFirmware)
{
    const api::ScanOutcome outcome{
        TunerBand::Fm, api::ScanMatch::Found,
        api::ScanStepCount{api_test::kStepsTaken},
        Frequency<kHz>{api_test::kStationKhz}, std::nullopt, "RAI"};

    EXPECT_EQ(api::serializeScanOutcome(outcome),
              R"({"status":"found","band":"fm","steps":7,)"
              R"("frequency_khz":98400,"station_name":"RAI"})");
}

// uses-cert: stamp GOLD E649-284B-656A-F3FC
TEST(ScanCodec, ADabServiceFoundCarriesItsAddress)
{
    const api::ScanOutcome outcome{
        TunerBand::Dab, api::ScanMatch::Found,
        api::ScanStepCount{api_test::kStepsTaken}, std::nullopt,
        addressOf(), ""};

    EXPECT_EQ(api::serializeScanOutcome(outcome),
              R"({"status":"found","band":"dab","steps":7,)"
              R"("freq_index":25,"service_id":1234,"component_id":5})");
}

// uses-cert: stamp GOLD A7FA-AF15-3648-D093
TEST(ScanCodec, ASearchThatFindsNothingSaysSo)
{
    EXPECT_EQ(api::serializeScanOutcome(api::ScanOutcome{}),
              R"({"status":"not_found","band":"fm","steps":0})");
}

// uses-cert: stamp GOLD 6362-8AF3-6F6F-A778
TEST(ScanCodec, AnFmBandScanListsItsStationsAndSaysItIsComplete)
{
    const api::BandScanView scan{{fmHit("RAI"), fmHit("")}, {},
                                 api::ScanCompleteness::Complete};

    EXPECT_EQ(
        api::serializeBandScan(scan),
        R"({"stations":[{"frequency_khz":98400,"rssi_dbuv":34,)"
        R"("snr_db":21,"station_name":"RAI"},{"frequency_khz":98400,)"
        R"("rssi_dbuv":34,"snr_db":21}],"complete":true})");
}

/// Choice 4c: a service of a partial list carries "partial":true, the
/// others nothing new.
// uses-cert: stamp GOLD 11B3-BFE4-65F8-E675
TEST(ScanCodec, ADabServiceOfAPartialListSaysSo)
{
    api::DabStationHit hit{Frequency<kHz>{api_test::kEnsembleKhz}, "12A",
                           addressOf(), "Radio"};
    hit.list = api::ScanCompleteness::Incomplete;
    const api::BandScanView scan{
        {}, {hit}, api::ScanCompleteness::Complete};

    EXPECT_EQ(api::serializeBandScan(scan),
              R"({"stations":[{"frequency_khz":223936,"channel":"12A",)"
              R"("freq_index":25,"service_id":1234,"component_id":5,)"
              R"("station_name":"Radio","partial":true}],"complete":true})");
}

// uses-cert: stamp GOLD 6A91-D0A0-684E-624B
TEST(ScanCodec, ADabBandScanCutShortSaysSo)
{
    const api::BandScanView scan{
        {},
        {{Frequency<kHz>{api_test::kEnsembleKhz}, "12A", addressOf(),
          "Radio"}},
        api::ScanCompleteness::Incomplete};

    EXPECT_EQ(api::serializeBandScan(scan),
              R"({"stations":[{"frequency_khz":223936,"channel":"12A",)"
              R"("freq_index":25,"service_id":1234,"component_id":5,)"
              R"("station_name":"Radio"}],"complete":false})");
}
