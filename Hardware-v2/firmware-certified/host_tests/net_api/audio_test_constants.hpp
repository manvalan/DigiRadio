// uses-cert: stamp-file GOLD 0DA6-4047-8704-2B14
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

}  // namespace api_test
