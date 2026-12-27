// uses-cert: stamp-file GOLD DDB8-8053-24A3-7CEB
/// @file
/// Bodies, values and answers of the tests of the trial routes of
/// POWER_UP and of the DAB injection. Data only.
#pragma once

#include <cstdint>
#include <string_view>

namespace trial_boot_test {

/// The paths of the routes.
constexpr char kPowerUpPath[] = "/api/trial/powerup";
constexpr char kInjectionPath[] = "/api/trial/dab-injection";
constexpr char kStatePath[] = "/api/trial/state";

/// A body with CTUN and TR_SIZE only, and its values.
constexpr std::string_view kSubsetBody = R"({"ctun":5,"tr_size":9})";
constexpr std::uint8_t kCtun = 5;
constexpr std::uint8_t kTrSize = 9;

/// Bodies the codec refuses: past a byte, a text, negative, not JSON.
constexpr std::string_view kPastByteBody = R"({"ibias":256})";
constexpr std::string_view kTextBody = R"({"arg9":"x"})";
constexpr std::string_view kNegativeBody = R"({"ibias_run":-1})";
constexpr std::string_view kNotJson = "ibias=4";

/// Bodies of the injection.
constexpr std::string_view kLowBody = R"({"mode":"low"})";
constexpr std::string_view kAutoBody = R"({"mode":"auto"})";
constexpr std::string_view kUnknownModeBody = R"({"mode":"middle"})";
constexpr std::string_view kHighAnswer = R"({"mode":"high"})";
constexpr std::string_view kLowAnswer = R"({"mode":"low"})";

/// A view: factory values, a pending IBIAS, and a fallback.
constexpr std::uint8_t kIbias = 40;
constexpr std::uint8_t kIbiasRun = 24;
constexpr std::uint8_t kTrim = 30;
constexpr std::uint8_t kArg9 = 16;
constexpr std::uint8_t kTrialIbias = 60;
constexpr std::string_view kTimeout = "timeout";
constexpr std::string_view kViewAnswer =
    R"({"factory":{"ibias":40,"ibias_run":24,"ctun":30,"tr_size":9,)"
    R"("arg9":16},"next":{},"pending":{"ibias":60},)"
    R"("fallback":{"discarded":{"ibias":60},"error":"timeout"},)"
    R"("applies":"next_power_on"})";
constexpr std::string_view kEmptyViewAnswer =
    R"({"factory":{},"next":{},"pending":{},"fallback":null,)"
    R"("applies":"next_power_on"})";

/// Parts of the answers.
constexpr std::string_view kOutOfRange = "out_of_range";
constexpr std::string_view kBadBody = "bad_body";
constexpr std::string_view kFallbackOn = R"("fallback":true)";

}  // namespace trial_boot_test
