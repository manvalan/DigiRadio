// uses-cert: stamp-file GOLD 2DD6-77AB-74CA-1D51
/// @file
/// Values of the factory audio profile of the legacy firmware.
#pragma once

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

}  // namespace api_test
