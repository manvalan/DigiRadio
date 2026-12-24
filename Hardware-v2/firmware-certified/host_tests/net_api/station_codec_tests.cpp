// uses-cert: stamp-file GOLD 65C3-F97D-265A-B053
/// @file
/// The JSON of the station endpoints against the legacy contract.

#include <array>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "api/station_codec.hpp"
#include "station_test_values.hpp"

namespace {

/// The legacy bytes of the two test stations.
constexpr std::string_view kJazzJson =
    R"({"name":"Jazz FM","band":"fm","fm_frequency_khz":101500,)"
    R"("preset_slot":3})";
constexpr std::string_view kBbcJson =
    R"({"name":"BBC","band":"dab","dab_freq_index":12,)"
    R"("dab_service_id":42,"dab_component_id":1})";

/// The text of the list that holds one station after parsing it.
// uses-cert: stamp GOLD 951D-ACF3-C299-9BED
std::string reparsed(std::string_view body)
{
    const auto station = api::parseStation(body);
    if (!station) {
        return "refused";
    }
    return api::serializeStations(std::vector<svc::Station>{*station});
}

/// The same station as the only element of the list.
// uses-cert: stamp GOLD 2288-C153-52A8-F4CA
std::string listOf(std::string_view station)
{
    return R"({"stations":[)" + std::string(station) + "]}";
}

// uses-cert: stamp GOLD D5C1-AF5F-88F0-444B
TEST(StationCodec, TheListHasTheLegacyBytes)
{
    const std::vector<svc::Station> stations{api_test::jazzStation(),
                                             api_test::bbcStation()};

    EXPECT_EQ(api::serializeStations(stations),
              R"({"stations":[)" + std::string(kJazzJson) + "," +
                  std::string(kBbcJson) + "]}");
}

// uses-cert: stamp GOLD BB83-C4B7-3A86-2AE9
TEST(StationCodec, AnEmptyListIsAnEmptyArray)
{
    EXPECT_EQ(api::serializeStations({}), R"({"stations":[]})");
}

// uses-cert: stamp GOLD 51E6-1BC3-A18F-05FD
TEST(StationCodec, AStationReadsBackAsItWasWritten)
{
    EXPECT_EQ(reparsed(kJazzJson), listOf(kJazzJson));
    EXPECT_EQ(reparsed(kBbcJson), listOf(kBbcJson));
}

// uses-cert: stamp GOLD C11D-78A6-37A3-BBC3
TEST(StationCodec, ADabStationNeedsOnlyItsEnsemble)
{
    constexpr std::string_view bare =
        R"({"name":"X","band":"dab","dab_freq_index":0})";

    EXPECT_EQ(reparsed(bare), listOf(bare));
}

// uses-cert: stamp GOLD 069D-31ED-16FF-8116
TEST(StationCodec, AnOptionalMemberOfAnotherKindIsLeftOut)
{
    EXPECT_EQ(reparsed(R"({"name":"X","band":"dab","dab_freq_index":0,)"
                       R"("dab_service_id":null,"preset_slot":"3"})"),
              listOf(R"({"name":"X","band":"dab","dab_freq_index":0})"));
}

// uses-cert: stamp GOLD 455E-E03C-4C2A-C80D
TEST(StationCodec, ANameWithAQuoteIsEscaped)
{
    constexpr std::string_view quoted =
        R"({"name":"a\"b","band":"dab","dab_freq_index":0})";

    EXPECT_EQ(reparsed(quoted), listOf(quoted));
}

/// Bodies the domain or the contract refuses.
constexpr auto kRefused = std::to_array<std::string_view>({
    "nonsense",
    R"({"band":"fm","fm_frequency_khz":101500})",
    R"({"name":"","band":"fm","fm_frequency_khz":101500})",
    R"({"name":"123456789012345678901234567890123","band":"fm",)"
    R"("fm_frequency_khz":101500})",
    R"({"name":"X","fm_frequency_khz":101500})",
    R"({"name":"X","band":"am","fm_frequency_khz":101500})",
    R"({"name":"X","band":"fm"})",
    R"({"name":"X","band":"fm","fm_frequency_khz":50000})",
    R"({"name":"X","band":"fm","fm_frequency_khz":101525})",
    R"({"name":"X","band":"fm","fm_frequency_khz":4295068796})",
    R"({"name":"X","band":"fm","fm_frequency_khz":101500,"preset_slot":0})",
    R"({"name":"X","band":"fm","fm_frequency_khz":101500,"preset_slot":21})",
    R"({"name":"X","band":"fm","fm_frequency_khz":101500,)"
    R"("preset_slot":4294967297})",
    R"({"name":"X","band":"dab"})",
    R"({"name":"X","band":"dab","dab_freq_index":38})",
    R"({"name":"X","band":"dab","dab_freq_index":0,"dab_service_id":-1})",
    R"({"name":"X","band":"dab","dab_freq_index":0,)"
    R"("dab_component_id":4294967296})",
});

// uses-cert: stamp GOLD DC98-E024-20F4-5DB7
TEST(StationCodec, BadStationsAreRefused)
{
    for (const std::string_view body : kRefused) {
        EXPECT_FALSE(api::parseStation(body).has_value()) << body;
    }
}

// uses-cert: stamp GOLD 637C-E293-7A96-1037
TEST(StationCodec, AnIndexIsReadFromTheRemoveBody)
{
    const auto index = api::parseStationIndex(R"({"index":2})");

    ASSERT_TRUE(index.has_value() && index->has_value());
    EXPECT_EQ((*index)->value(), 2U);
}

// uses-cert: stamp GOLD A06E-6610-8F67-F27C
TEST(StationCodec, BadIndexesAreRefused)
{
    for (const std::string_view body :
         {R"({})", R"({"index":-1})", R"({"index":4294967296})",
          R"({"index":"1"})", "x"}) {
        EXPECT_FALSE(api::parseStationIndex(body).has_value()) << body;
    }
}

// uses-cert: stamp GOLD A295-B0A9-DE09-31F5
TEST(StationCodec, AMoveIsReadFromTheReorderBody)
{
    const auto move = api::parseStationMove(R"({"from":1,"to":0})");

    ASSERT_TRUE(move.has_value() && move->has_value());
    EXPECT_EQ((*move)->from.value(), 1U);
    EXPECT_EQ((*move)->to.value(), 0U);
}

// uses-cert: stamp GOLD EDC3-DBD8-ACBF-BD3C
TEST(StationCodec, BadMovesAreRefused)
{
    for (const std::string_view body :
         {R"({"from":1})", R"({"to":1})", R"({"from":-1,"to":0})", "x"}) {
        EXPECT_FALSE(api::parseStationMove(body).has_value()) << body;
    }
}

}  // namespace
