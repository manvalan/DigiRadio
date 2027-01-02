// uses-cert: stamp-file GOLD 2895-26A0-8612-8759
/// @file
/// Values of the tests of the BLE switch of the trial image, written here
/// apart from the production ones so that a change of those makes the
/// tests fail.
#pragma once

#include "core/quantity.hpp"

namespace ble_maint_test {

/// How long "off" lasts, as approved by the Architect: 30 minutes.
constexpr core::Delay<core::ms> kApprovedOffLimit{1800000};

/// An instant of the boot at which the tests set the switch.
constexpr core::Delay<core::ms> kSetAt{5000};

/// Bodies of the route, exactly as a client would read them.
constexpr char kNormalAbsentRunning[] =
    R"({"mode":"normal","password":"absent","ble":"running"})";
constexpr char kOffPresentRunning[] =
    R"({"mode":"off","password":"present","ble":"running"})";
constexpr char kOnAbsentNotStarted[] =
    R"({"mode":"on","password":"absent","ble":"not_started"})";
constexpr char kNormalPresentNoPassword[] =
    R"({"mode":"normal","password":"present","ble":"no_password"})";
constexpr char kBadModeBody[] = R"({"error":"bad_mode"})";
constexpr char kRecordFailedBody[] = R"({"error":"record_failed"})";

/// Bodies of a PUT.
constexpr char kPutOff[] = R"({"mode":"off"})";
constexpr char kPutOn[] = R"({"mode":"on"})";
constexpr char kPutUpper[] = R"({"mode":"OFF"})";
constexpr char kPutNoMode[] = R"({"state":"off"})";
constexpr char kPutNotJson[] = "mode=off";

/// The random password when every random byte is 1: the second letter of
/// the alphabet, as long as the longest password.
constexpr char kPasswordOfOnes[] =
    "BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB";

}  // namespace ble_maint_test
