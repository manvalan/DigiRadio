// uses-cert: stamp-file GOLD 57F1-EC08-A5E6-D17F
/// @file
/// Words of the "fs" health member and of the filesystem check. This file
/// holds values only.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

namespace storage_health {

inline constexpr std::string_view kSectionName = "fs";
inline constexpr std::string_view kCheckName = "filesystem";

/// In the order of storage::FsTarget.
inline constexpr std::array<std::string_view, 2> kTargetNames{"external",
                                                             "none"};
/// In the order of storage::FsState.
inline constexpr std::array<std::string_view, 5> kStateNames{
    "starting", "mounted", "unavailable", "formatting", "task_failed"};
/// In the order of storage::FsReason.
inline constexpr std::array<std::string_view, 11> kReasonNames{
    "none",          "not_run",       "unknown_part",  "wrong_part",
    "absent",        "read_failed",   "busy",          "mount_failed",
    "format_failed", "blank_waiting", "format_interrupted"};

inline constexpr std::string_view kTargetField = "target";
inline constexpr std::string_view kStateField = "state";
inline constexpr std::string_view kReasonField = "reason";
inline constexpr std::string_view kU3Field = "u3";
inline constexpr std::string_view kTotalField = "total_bytes";
inline constexpr std::string_view kUsedField = "used_bytes";
inline constexpr std::string_view kNull = "null";
/// Member with the format that runs, null when none does.
inline constexpr std::string_view kFormatField = "format";
/// Blocks the format already erased.
inline constexpr std::string_view kDoneField = "done";
/// Blocks the format erases in all.
inline constexpr std::string_view kBlocksField = "total";
/// Seconds since the fs task took the format.
inline constexpr std::string_view kElapsedField = "elapsed_s";
/// Member with why the last failed format of this boot failed, or null.
inline constexpr std::string_view kFormatErrorField = "format_error";
/// Member with the seconds since U3 last answered its ID, or null.
inline constexpr std::string_view kIdAgeField = "id_age_s";

/// Digits of a byte written in hexadecimal.
inline constexpr std::string_view kHexDigits = "0123456789abcdef";
/// Bits of one hexadecimal digit and the mask that keeps it.
inline constexpr unsigned kHexBits = 4;
inline constexpr unsigned kHexMask = 0x0F;

}  // namespace storage_health
