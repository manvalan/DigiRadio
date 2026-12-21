// uses-cert: stamp-file GOLD BDF9-2BB9-064F-8ED0
/// @file
/// Values of the factory audio profile of the legacy firmware.
#pragma once

#include <string_view>

#include "api/audio_views.hpp"

namespace api_test {

/// Centre frequencies and Q of the factory bands.
constexpr api::EqBandView kFactoryBands[] = {
    {0, 20, 1.414, true}, {0, 100, 1, false},  {0, 400, 1, false},
    {0, 1000, 1, false},  {0, 3000, 1, false}, {0, 8000, 1, false}};

/// The body the legacy firmware writes for the factory profile.
constexpr char kFactoryBody[] =
    R"({"active_source":"radio","master":{"left_db":0,"right_db":0},)"
    R"("eq":[{"gain_db":0,"center_hz":20,"q":1.414,"locked":true},)"
    R"({"gain_db":0,"center_hz":100,"q":1,"locked":false},)"
    R"({"gain_db":0,"center_hz":400,"q":1,"locked":false},)"
    R"({"gain_db":0,"center_hz":1000,"q":1,"locked":false},)"
    R"({"gain_db":0,"center_hz":3000,"q":1,"locked":false},)"
    R"({"gain_db":0,"center_hz":8000,"q":1,"locked":false}],)"
    R"("enhancements":{"stereo_level":0,"bass_level":0}})";

/// Values of the round trip of the parser.
constexpr double kLeftDb = -20.5;
constexpr double kRightDb = 3;
constexpr double kBandGain = 4.25;
constexpr std::uint32_t kBandHz = 500;
constexpr double kBandQ = 0.707;
constexpr std::uint8_t kStereo = 40;
constexpr std::uint8_t kBass = 75;

/// Ends of the ranges of the parser.
constexpr double kLowestDb = -96;
constexpr double kHighestDb = 12;
constexpr std::uint32_t kHighestHz = 20000;

/// PUT /api/audio/profile as the iOS app encodes it: no "index", "locked" or
/// "voice_clean", long decimals from its volume curve and sliders, and the
/// enhancements zeroed because they go to their own endpoints.
constexpr std::string_view kAppProfile =
    R"({"active_source":"radio",)"
    R"("master":{"left_db":-18.947368421052634,)"
    R"("right_db":-18.947368421052634},)"
    R"("eq":[{"gain_db":-1.0000000000000002,"center_hz":20,"q":1.414},)"
    R"({"gain_db":3.5999999999999996,"center_hz":100,"q":1},)"
    R"({"gain_db":2,"center_hz":400,"q":1},)"
    R"({"gain_db":4,"center_hz":1000,"q":1},)"
    R"({"gain_db":0.1,"center_hz":3000,"q":1},)"
    R"({"gain_db":-11.999999999999998,"center_hz":8000,"q":1}],)"
    R"("enhancements":{"stereo_level":0,"bass_level":0}})";

/// The same kind of body with the ends of the master fader, the members in
/// another order and a member a newer app could add.
constexpr std::string_view kAppProfileEnds =
    R"({"enhancements":{"bass_level":35,"voice_clean":true,)"
    R"("stereo_level":15},)"
    R"("eq":[{"q":1.414,"gain_db":12,"center_hz":20},)"
    R"({"q":1,"gain_db":-96,"center_hz":100},)"
    R"({"q":1,"gain_db":0,"center_hz":400},)"
    R"({"q":1,"gain_db":0,"center_hz":1000},)"
    R"({"q":1,"gain_db":0,"center_hz":3000},)"
    R"({"q":1,"gain_db":0,"center_hz":8000}],)"
    R"("master":{"right_db":12,"left_db":-96},)"
    R"("active_source":"bluetooth"})";

/// Values written in the bodies above.
constexpr double kAppMasterDb = -18.947368421052634;
constexpr double kAppSecondGain = 3.5999999999999996;
constexpr std::uint32_t kAppSecondHz = 100;
constexpr double kAppFirstQ = 1.414;
constexpr std::uint8_t kAppStereo = 15;
constexpr std::uint8_t kAppBass = 35;

}  // namespace api_test
