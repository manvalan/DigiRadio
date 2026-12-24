// uses-cert: stamp-file GOLD FD5A-0271-D6F2-E373
/// @file
/// Member names and tokens of the EEPROM answers. Values only: no function
/// lives here.
#pragma once

#include <array>
#include <string_view>

namespace api {

/// Members of the EEPROM report.
constexpr std::string_view kU14StateKey = "state";
constexpr std::string_view kU14PhaseKey = "phase";
constexpr std::string_view kU14ReasonKey = "reason";
constexpr std::string_view kU14SignatureKey = "signature";
constexpr std::string_view kU14CrcKey = "observed_crc32";
constexpr std::string_view kU14DoneKey = "done_percent";
constexpr std::string_view kU14CheckedKey = "checked_ms";

/// Body status of an accepted read.
constexpr std::string_view kU14StartedToken = "started";

/// Texts of U14Verdict, in its order.
constexpr std::array<std::string_view, 5> kU14VerdictTokens{
    "not_verified", "same", "different", "blank", "unreadable"};

/// Texts of U14Work, in its order.
constexpr std::array<std::string_view, 3> kU14WorkTokens{
    "idle", "preparing", "reading"};

/// Texts of U14Reason, in its order.
constexpr std::array<std::string_view, 11> kU14ReasonTokens{"bus",
    "wrong_signature", "bad_status", "bad_image", "bad_address",
    "writer_start", "analog_off", "update_running", "bridge_active", "busy",
    "wrong_source"};

}  // namespace api
