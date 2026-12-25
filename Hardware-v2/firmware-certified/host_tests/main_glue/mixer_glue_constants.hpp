// uses-cert: stamp-file GOLD DC20-65AD-02E1-5831
/// @file
/// Values of the tests of the composed mixer route.
#pragma once

#include "core/quantity.hpp"

namespace app_test {

/// What the app asks, and the gain and volume that come of it.
constexpr char kMixerRequest[] =
    R"({"inputs":[{"id":"bluetooth","level_db":-3},)"
    R"({"id":"radio","muted":true}],)"
    R"("outputs":[{"id":"bt_speaker","level_db":-25,"muted":true}]})";
constexpr double kAskedTrimDb = -3.0;
constexpr double kAskedVolumeDb = -25.0;
constexpr core::Level<core::ddB> kAskedSpeaker{-250};
constexpr core::Level<core::ddB> kOtherSpeaker{-200};

/// The speaker raised, and the trim lowered.
constexpr char kRaiseSpeaker[] =
    R"({"outputs":[{"id":"bt_speaker","level_db":-5}]})";
constexpr char kLowerTrim[] =
    R"({"inputs":[{"id":"bluetooth","level_db":-6}]})";

/// The radio and the speaker closed with the speaker lowered, and the radio
/// opened again.
constexpr char kCloseAndLower[] =
    R"({"inputs":[{"id":"radio","muted":true}],)"
    R"("outputs":[{"id":"bt_speaker","level_db":-50,"muted":true}]})";
constexpr char kOpenRadio[] =
    R"({"inputs":[{"id":"radio","muted":false}]})";

}  // namespace app_test
