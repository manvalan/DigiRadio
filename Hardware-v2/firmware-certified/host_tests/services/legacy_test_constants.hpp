// uses-cert: stamp-file GOLD 2121-BD9E-8723-7404
/// @file
/// Values used by the tests of the legacy station migration.
#pragma once

#include "core/quantity.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace legacy_test {

/// Texts that are well-formed UTF-8 without control characters.
inline constexpr std::array<std::string_view, 5> kPrintableTexts{
    "Rai Radio 3", "Citt\xC3\xA0", "\xE2\x82\xAC", "\xF0\x9F\x8E\xB5",
    "\xED\x9F\xBF"};

/// Texts that are not: stray and missing bytes, an overlong form, a
/// surrogate, a code above U+10FFFF and control characters.
inline constexpr std::array<std::string_view, 10> kUnprintableTexts{
    "\xC3",
    "\x80",
    "\xC0\xAF",
    "\xED\xA0\x80",
    "\xF4\x90\x80\x80",
    "\xE2\x82",
    "A\xC3(",
    std::string_view("A\0B", sizeof("A\0B") - 1),
    "A\nB",
    "A\x7F"};

/// A text as the legacy stored it, and what the legacy showed.
// uses-cert: stamp GOLD 1FA0-7D81-B214-D64A
struct Unescaped {
    /// The stored text.
    std::string_view stored;
    /// What it stands for.
    std::string_view shown;
};

inline constexpr std::array<Unescaped, 9> kUnescapedTexts{{
    {R"(Rai 3)", "Rai 3"},
    {R"(a\\b\/c\"d)", "a\\b/c\"d"},
    {R"(\b\f\n\r\t)", "\b\f\n\r\t"},
    {R"(Citt\u00e0 \u20AC)", "Citt\xC3\xA0 \xE2\x82\xAC"},
    {R"(\ud83c\udfb5)", "\xF0\x9F\x8E\xB5"},
    {R"(\ud83c!)", "\xED\xA0\xBC!"},
    {R"(\x \u12 \u12G4)", R"(\x \u12 \u12G4)"},
    {"a\\", "a\\"},
    {"", ""},
}};

/// An object with a name and a frequency, spaced as JSON allows.
inline constexpr char kFields[] =
    "{\"name\": \t\r\n\"Citt\\u00e0\",\"fm_frequency_khz\": 99500}";
inline constexpr std::uint32_t kFieldKhz = 99500;

/// A number for a text, an unclosed text, a quoted and an oversized number
/// and no slot at all.
inline constexpr char kWrongFields[] =
    "{\"band\":1,\"fm_frequency_khz\":\"99500\","
    "\"dab_freq_index\":99999999999,\"name\":\"open}";

/// The list of the plan: an FM station on key 1 and a DAB station.
inline constexpr char kValidList[] =
    R"({"stations":[{"name":"Rai 3","band":"fm","fm_frequency_khz":99500,)"
    R"("preset_slot":1},{"name":"Radio X","band":"dab",)"
    R"("dab_freq_index":12,"dab_service_id":20993,"dab_component_id":7}]})";
inline constexpr char kFirstName[] = "Rai 3";
inline constexpr char kSecondName[] = "Radio X";
inline constexpr core::Frequency<core::kHz> kFirstKhz{99500};
inline constexpr int kFirstSlot = 1;
inline constexpr std::uint8_t kSecondIndex = 12;
inline constexpr std::uint32_t kSecondService = 20993;
inline constexpr std::uint32_t kSecondComponent = 7;

inline constexpr std::array<std::string_view, 3> kEmptyLists{
    R"({"stations":[]})", " {\n\"stations\" : [ ] } \n",
    "{\t\"stations\":\r[]}"};

/// Texts that are not a whole legacy list.
inline constexpr std::array<std::string_view, 12> kBrokenLists{
    "",
    "ciao",
    "{}",
    R"({"stations":1})",
    R"({"stations":[)",
    R"({"stations":[{"name":"Rai 3","band":"fm","fm_frequ)",
    R"({"stations":[{"name":"A","band":"fm","fm_frequency_khz":99500})",
    R"({"stations":[{}])",
    R"({"stations":[{},]})",
    R"({"stations":[{}{}]})",
    R"({"stations":[7]})",
    R"({"stations":[]}x)"};

/// A list of one good station and four the new rules refuse: below the band,
/// off the raster, a name that is not UTF-8 and a repeated frequency.
inline constexpr char kPartlyRefused[] =
    "{\"stations\":["
    "{\"name\":\"Low\",\"band\":\"fm\",\"fm_frequency_khz\":76000},"
    "{\"name\":\"Off\",\"band\":\"fm\",\"fm_frequency_khz\":99525},"
    "{\"name\":\"\xC3\",\"band\":\"fm\",\"fm_frequency_khz\":90000},"
    "{\"name\":\"Rai 3\",\"band\":\"fm\",\"fm_frequency_khz\":99500},"
    "{\"name\":\"Again\",\"band\":\"fm\",\"fm_frequency_khz\":99500}]}";
inline constexpr int kPartlyRefusedSkipped = 4;

/// One station object each, all refused.
inline constexpr std::array<std::string_view, 12> kRefusedStations{
    R"({"band":"fm","fm_frequency_khz":99500})",
    R"({"name":"","band":"fm","fm_frequency_khz":99500})",
    R"({"name":"abcdefghijklmnopqrstuvwxyz0123456","band":"fm",)"
    R"("fm_frequency_khz":99500})",
    R"({"name":"A\n","band":"fm","fm_frequency_khz":99500})",
    R"({"name":"A","fm_frequency_khz":99500})",
    R"({"name":"A","band":"am","fm_frequency_khz":99500})",
    R"({"name":"A","band":"fm"})",
    R"({"name":"A","band":"dab"})",
    R"({"name":"A","band":"dab","dab_freq_index":38})",
    R"({"name":"A","band":"dab","dab_freq_index":256})",
    R"({"name":"A","band":"fm","fm_frequency_khz":99500,"preset_slot":0})",
    R"({"name":"A","band":"fm","fm_frequency_khz":99500,"preset_slot":21})"};

/// A component without a service, and one above 16 bits.
inline constexpr char kDroppedComponents[] =
    R"({"stations":[{"name":"A","band":"dab","dab_freq_index":1,)"
    R"("dab_component_id":7},{"name":"B","band":"dab","dab_freq_index":2,)"
    R"("dab_service_id":5,"dab_component_id":65536}]})";

/// Two stations on the same preset key.
inline constexpr char kSameSlot[] =
    R"({"stations":[{"name":"A","band":"fm","fm_frequency_khz":99500,)"
    R"("preset_slot":3},{"name":"B","band":"fm","fm_frequency_khz":99600,)"
    R"("preset_slot":3}]})";

/// Pieces to build long lists.
inline constexpr char kListStart[] = "{\"stations\":[";
inline constexpr char kListEnd[] = "]}";
inline constexpr char kStationStart[] =
    "{\"name\":\"N\",\"band\":\"fm\",\"fm_frequency_khz\":";
inline constexpr core::Frequency<core::kHz> kSpacingKhz{100};
inline constexpr core::Frequency<core::kHz> kLowestKhz{87500};
inline constexpr std::size_t kOneTooMany = 21;
inline constexpr std::size_t kManyEmptyObjects = 300;
inline constexpr int kCounterCeiling = 255;

/// Keys as the fake NVS files them: namespace, slash, key.
inline constexpr char kLegacyKey[] = "digiradio/station_list";
inline constexpr char kOtherLegacyKey[] = "digiradio/wifi_pwd";
inline constexpr char kOtherValue[] = "secret";

}  // namespace legacy_test
