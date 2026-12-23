// uses-cert: stamp-file GOLD 543C-8D3B-B68D-9D8D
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
inline constexpr std::array<std::string_view, 4> kStateNames{
    "starting", "mounted", "unavailable", "formatting"};
/// In the order of storage::FsReason.
inline constexpr std::array<std::string_view, 9> kReasonNames{
    "none",        "not_run", "unknown_part", "wrong_part", "absent",
    "read_failed", "busy",    "mount_failed", "format_failed"};

inline constexpr std::string_view kTargetField = "target";
inline constexpr std::string_view kStateField = "state";
inline constexpr std::string_view kReasonField = "reason";
inline constexpr std::string_view kU3Field = "u3";
inline constexpr std::string_view kTotalField = "total_bytes";
inline constexpr std::string_view kUsedField = "used_bytes";
inline constexpr std::string_view kFormatMsField = "format_ms";
inline constexpr std::string_view kBlockMaxMsField = "block_max_ms";
inline constexpr std::string_view kTailMsField = "tail_ms";
inline constexpr std::string_view kMountMsField = "mount_ms";
inline constexpr std::string_view kSilenceMsField = "fs_silence_max_ms";
inline constexpr std::string_view kStackFsField = "stack_min_free_fs";
inline constexpr std::string_view kStackServicesField = "stack_min_free_svc";
inline constexpr std::string_view kNull = "null";

/// Digits of a byte written in hexadecimal.
inline constexpr std::string_view kHexDigits = "0123456789abcdef";
/// Bits of one hexadecimal digit and the mask that keeps it.
inline constexpr unsigned kHexBits = 4;
inline constexpr unsigned kHexMask = 0x0F;

}  // namespace storage_health
