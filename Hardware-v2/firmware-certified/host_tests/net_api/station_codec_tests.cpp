// uses-cert: stamp-file GOLD 8420-32F0-4653-E88C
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
// uses-cert: stamp GOLD CCFC-F149-F4D3-1991
std::string reparsed(std::string_view body)
{
    const auto station = api::parseStation(body);
    if (!station) {
        return "refused";
    }
    return api::serializeStations(std::vector<svc::Station>{*station});
}

/// The same station as the only element of the list.
// uses-cert: stamp GOLD BBAE-23BB-3287-8B7E
std::string listOf(std::string_view station)
{
    return R"({"stations":[)" + std::string(station) + "]}";
}

// uses-cert: stamp GOLD 8CD1-3582-494A-E404
TEST(StationCodec, TheListHasTheLegacyBytes)
{
    const std::vector<svc::Station> stations{api_test::jazzStation(),
                                             api_test::bbcStation()};

    EXPECT_EQ(api::serializeStations(stations),
              R"({"stations":[)" + std::string(kJazzJson) + "," +
                  std::string(kBbcJson) + "]}");
}

// uses-cert: stamp GOLD 599D-2D5C-5501-EC32
TEST(StationCodec, AnEmptyListIsAnEmptyArray)
{
    EXPECT_EQ(api::serializeStations({}), R"({"stations":[]})");
}

// uses-cert: stamp GOLD B7C6-5420-D5F6-FD24
TEST(StationCodec, AStationReadsBackAsItWasWritten)
{
    EXPECT_EQ(reparsed(kJazzJson), listOf(kJazzJson));
    EXPECT_EQ(reparsed(kBbcJson), listOf(kBbcJson));
}

// uses-cert: stamp GOLD 9DAB-A354-64C8-1850
TEST(StationCodec, ADabStationNeedsOnlyItsEnsemble)
{
    constexpr std::string_view bare =
        R"({"name":"X","band":"dab","dab_freq_index":0})";

    EXPECT_EQ(reparsed(bare), listOf(bare));
}

// uses-cert: stamp GOLD 98EA-CB91-5123-0B29
TEST(StationCodec, AnOptionalMemberOfAnotherKindIsLeftOut)
{
    EXPECT_EQ(reparsed(R"({"name":"X","band":"dab","dab_freq_index":0,)"
                       R"("dab_service_id":null,"preset_slot":"3"})"),
              listOf(R"({"name":"X","band":"dab","dab_freq_index":0})"));
}

// uses-cert: stamp GOLD 3571-CCD5-26FD-AC0E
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

// uses-cert: stamp GOLD CE87-3DF2-558C-5AFF
TEST(StationCodec, BadStationsAreRefused)
{
    for (const std::string_view body : kRefused) {
        EXPECT_FALSE(api::parseStation(body).has_value()) << body;
    }
}

// uses-cert: stamp GOLD 123A-2FAE-F4B2-FAEC
TEST(StationCodec, AnIndexIsReadFromTheRemoveBody)
{
    const auto index = api::parseStationIndex(R"({"index":2})");

    ASSERT_TRUE(index.has_value() && index->has_value());
    EXPECT_EQ((*index)->value(), 2U);
}

// uses-cert: stamp GOLD 1797-1FC2-F356-1026
TEST(StationCodec, BadIndexesAreRefused)
{
    for (const std::string_view body :
         {R"({})", R"({"index":-1})", R"({"index":4294967296})",
          R"({"index":"1"})", "x"}) {
        EXPECT_FALSE(api::parseStationIndex(body).has_value()) << body;
    }
}

// uses-cert: stamp GOLD 6822-8B60-43B8-8A55
TEST(StationCodec, AMoveIsReadFromTheReorderBody)
{
    const auto move = api::parseStationMove(R"({"from":1,"to":0})");

    ASSERT_TRUE(move.has_value() && move->has_value());
    EXPECT_EQ((*move)->from.value(), 1U);
    EXPECT_EQ((*move)->to.value(), 0U);
}

// uses-cert: stamp GOLD AFC0-3099-15CA-F197
TEST(StationCodec, BadMovesAreRefused)
{
    for (const std::string_view body :
         {R"({"from":1})", R"({"to":1})", R"({"from":-1,"to":0})", "x"}) {
        EXPECT_FALSE(api::parseStationMove(body).has_value()) << body;
    }
}

}  // namespace
