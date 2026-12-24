// uses-cert: stamp-file GOLD 6D22-AE83-5727-F978
/// @file
/// Limits of the files of the volume. This file holds values only.
#pragma once

#include <cstddef>
#include <string_view>

namespace storage {

/// Most files the store keeps.
inline constexpr std::size_t kMaxFiles = 16;
/// Block in which a stored file is compared with a new one.
inline constexpr std::size_t kCompareBytes = 4096;
/// Longest file name.
inline constexpr std::size_t kMaxFileNameBytes = 31;
/// Characters a file name may hold.
inline constexpr std::string_view kFileNameChars =
    "abcdefghijklmnopqrstuvwxyz0123456789._-";
/// Ending of a file that is still being written.
inline constexpr std::string_view kTempSuffix = ".tmp";

}  // namespace storage
