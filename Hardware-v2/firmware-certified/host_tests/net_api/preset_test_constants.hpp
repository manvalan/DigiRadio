// uses-cert: stamp-file GOLD 2E18-C432-856A-C95F
/// @file
/// Bodies of the sound preset contract tests.
#pragma once

#include <array>

namespace api_test {

/// The user preset of the sample bank.
constexpr int kMineId = 11;
constexpr int kMineStereo = 40;
constexpr int kMineBass = 60;
constexpr double kMineFirstGain = -3;
constexpr double kMineSecondGain = 1.5;

/// A route, a good body and the write it asks for.
// uses-cert: stamp GOLD 4C0E-3BFE-F3B7-855D
struct PresetWrite {
    /// Body sent.
    const char* body;
    /// Line the fake records.
    const char* line;
};

/// Recalls at the edges of both ranges.
constexpr auto kApplies = std::to_array<PresetWrite>(
    {{R"({"id":0})", "apply 0"}, {R"({"id":5})", "apply 5"},
     {R"({"id":10})", "apply 10"}, {R"({"id":19})", "apply 19"}});

/// Saves at the edges of the slot and of the name.
constexpr auto kSaves = std::to_array<PresetWrite>(
    {{R"({"slot":0,"name":"a"})", "save 0 a"},
     {R"({"slot":9,"name":"fifteen-bytes!!"})", "save 9 fifteen-bytes!!"},
     {R"({"slot":1,"name":"Città"})", "save 1 Città"}});

/// Erases at the edges of the slot.
constexpr auto kErases = std::to_array<PresetWrite>(
    {{R"({"slot":0})", "erase 0"}, {R"({"slot":9})", "erase 9"}});

/// Defaults with a preset, without and mixed.
constexpr auto kDefaults = std::to_array<PresetWrite>(
    {{R"({"radio":1,"stream":10})", "defaults 1 10"},
     {R"({"radio":null,"stream":null})", "defaults none none"},
     {R"({"radio":19,"stream":null})", "defaults 19 none"}});

/// Bodies that name no preset.
constexpr auto kBadIds = std::to_array<const char*>(
    {"", "x", "{}", R"({"id":6})", R"({"id":9})", R"({"id":20})",
     R"({"id":-1})", R"({"id":1.5})", R"({"id":"1"})", R"({"id":null})"});

/// Bodies that save nothing.
constexpr auto kBadSaves = std::to_array<const char*>(
    {"", R"({"slot":0})", R"({"name":"a"})", R"({"slot":10,"name":"a"})",
     R"({"slot":-1,"name":"a"})", R"({"slot":0,"name":""})",
     R"({"slot":0,"name":"sixteen-bytes!!!"})",
     R"({"slot":0,"name":"a\nb"})", R"({"slot":0,"name":"a\"b"})",
     R"({"slot":0,"name":"a\\b"})", R"({"slot":0,"name":"a\u007fb"})",
     R"({"slot":0,"name":1})"});

/// Bodies that erase nothing.
constexpr auto kBadSlots = std::to_array<const char*>(
    {"", "{}", R"({"slot":10})", R"({"slot":-1})", R"({"slot":"0"})"});

/// Bodies that set no defaults.
constexpr auto kBadDefaults = std::to_array<const char*>(
    {"", "{}", R"({"radio":1})", R"({"stream":1})",
     R"({"radio":6,"stream":null})", R"({"radio":null,"stream":"1"})"});

/// The list of the sample bank.
constexpr char kBankJson[] =
    R"({"factory":[{"id":0,"name":"Flat",)"
    R"("eq":[0.0,0.0,0.0,0.0,0.0,0.0],"stereo_level":0,"bass_level":0}],)"
    R"("user":[null,{"slot":1,"id":11,"name":"Mine",)"
    R"("eq":[-3.0,1.5,0.0,0.0,0.0,0.0],"stereo_level":40,"bass_level":60},)"
    R"(null,null,null,null,null,null,null,null],)"
    R"("defaults":{"radio":11,"stream":null},"last":0})";

}  // namespace api_test
