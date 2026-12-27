// uses-cert: stamp-file GOLD 2261-792C-D214-FD08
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
constexpr char kRaiseTrim[] =
    R"({"inputs":[{"id":"bluetooth","level_db":-3}]})";

/// An input raised from unity, with the speaker muted or lowered.
constexpr char kMuteAndRaise[] =
    R"({"inputs":[{"id":"bluetooth","level_db":3}],)"
    R"("outputs":[{"id":"bt_speaker","muted":true}]})";
constexpr char kLowerAndRaise[] =
    R"({"inputs":[{"id":"bluetooth","level_db":3}],)"
    R"("outputs":[{"id":"bt_speaker","level_db":-50}]})";
constexpr double kLoweredVolumeDb = -50.0;

/// The radio and the speaker closed with the speaker lowered, and the radio
/// opened again.
constexpr char kCloseAndLower[] =
    R"({"inputs":[{"id":"radio","muted":true}],)"
    R"("outputs":[{"id":"bt_speaker","level_db":-50,"muted":true}]})";
constexpr char kOpenRadio[] =
    R"({"inputs":[{"id":"radio","muted":false}]})";

/// A volume of the audio profile above the chip's, in dB as a body gives it.
constexpr char kLoudProfileDb[] = "-5";

/// Requests of the mixer of v6: the optical output muted with the speaker
/// raised; the radio muted and the ESP32 input opened with the speaker
/// lowered.
constexpr char kMuteOutputAndRaise[] =
    R"({"outputs":[{"id":"toslink","muted":true},)"
    R"({"id":"bt_speaker","level_db":-5}]})";
constexpr char kMixedScene[] =
    R"({"inputs":[{"id":"radio","muted":true},)"
    R"({"id":"esp32","level_db":0}],)"
    R"("outputs":[{"id":"bt_speaker","level_db":-50}]})";

/// Strips as the body of GET of v6 starts them.
constexpr char kToslinkShownMuted[] =
    R"({"id":"toslink","level_db":0.0,"muted":true,)";
constexpr char kRadioShownMuted[] =
    R"({"id":"radio","level_db":0.0,"muted":true,)";
constexpr char kEsp32ShownAsShipped[] =
    R"({"id":"esp32","level_db":-80.0,)";

/// Bluetooth opened, its scene asked and the answer to both.
constexpr char kOpenBluetooth[] =
    R"({"inputs":[{"id":"bluetooth","level_db":0}]})";
constexpr char kPhoneScene[] = R"({"kind":"factory","id":"bluetooth"})";
constexpr char kNoBluetoothBody[] =
    R"({"error":"input_unavailable","input":"bluetooth"})";

/// The end of each input strip of an untouched radio, without meters.
constexpr char kRadioShownAvailable[] =
    R"({"id":"radio","level_db":0.0,"muted":false,"level":"variable",)"
    R"("mute":"ramped","min_db":-80,"max_db":12,"meter_db":null,)"
    R"("available":true})";
constexpr char kBluetoothShownUnavailable[] =
    R"({"id":"bluetooth","level_db":-80.0,"muted":false,)"
    R"("level":"variable","mute":"ramped","min_db":-80,"max_db":12,)"
    R"("meter_db":null,"available":false})";
constexpr char kEsp32ShownAvailable[] =
    R"({"id":"esp32","level_db":-80.0,"muted":false,"level":"variable",)"
    R"("mute":"ramped","min_db":-80,"max_db":12,"meter_db":null,)"
    R"("available":true})";

/// The esp32 input opened and the radio closed, as a scene may leave them,
/// and every input closed (-80 dB is the closed level).
constexpr char kOnlyEsp32[] =
    R"({"inputs":[{"id":"esp32","level_db":0},)"
    R"({"id":"radio","level_db":-80}]})";
constexpr char kEveryInputClosed[] =
    R"({"inputs":[{"id":"radio","level_db":-80}]})";
/// The radio muted and the speaker lowered, with Bluetooth opened.
constexpr char kMixedWithBluetooth[] =
    R"({"inputs":[{"id":"radio","muted":true},)"
    R"({"id":"bluetooth","level_db":0}],)"
    R"("outputs":[{"id":"bt_speaker","level_db":-50}]})";

/// The radio input opened again.
constexpr char kReopenRadio[] =
    R"({"inputs":[{"id":"radio","level_db":0}]})";

}  // namespace app_test
