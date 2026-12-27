// uses-cert: stamp-file GOLD 8E01-257E-03B5-D021
/// @file
/// Words the parts of the "services" health section write. Each table is
/// indexed by the value of its enum.
#pragma once

#include <array>
#include <string_view>

namespace compose {

/// Names of the members.
inline constexpr char kStationsPartName[] = "stations";
inline constexpr char kPlaybackPartName[] = "playback";
inline constexpr char kSourcePartName[] = "source";

/// Fields of the stations part; short, to stay in its quota.
inline constexpr char kListField[] = "list";
inline constexpr char kCountField[] = "n";
inline constexpr char kMigrationField[] = "mig";
inline constexpr char kSkippedField[] = "skip";

/// Fields of the playback part.
inline constexpr char kLoadField[] = "load";
inline constexpr char kWriteField[] = "write";
inline constexpr char kResumeField[] = "resume";

/// Fields of the source part.
inline constexpr char kNowField[] = "now";
inline constexpr char kStandbyField[] = "standby";
inline constexpr char kRouteField[] = "route";

/// svc::StationListCondition.
inline constexpr auto kListWords = std::to_array<std::string_view>(
    {"not_loaded", "loaded", "unreadable"});

/// svc::LegacyMigration.
inline constexpr auto kMigrationWords = std::to_array<std::string_view>(
    {"not_run", "not_needed", "nothing", "imported", "broken", "retry"});

/// svc::PlaybackLoad.
inline constexpr auto kLoadWords = std::to_array<std::string_view>(
    {"not_loaded", "loaded", "empty", "corrupt", "unknown_version",
     "read_failed"});

/// svc::PlaybackWrite.
inline constexpr auto kWriteWords =
    std::to_array<std::string_view>({"none", "written", "failed"});

/// svc::ResumeStage.
inline constexpr auto kResumeWords = std::to_array<std::string_view>(
    {"waiting", "source", "station", "done", "failed", "startup_volume"});

/// svc::AudioSource.
inline constexpr auto kSourceWords = std::to_array<std::string_view>(
    {"fm", "dab", "bluetooth", "esp32", "beep"});

/// compose::RouteView.
inline constexpr auto kRouteWords =
    std::to_array<std::string_view>({"pending", "routed", "failed"});

}  // namespace compose
