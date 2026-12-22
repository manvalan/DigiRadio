// uses-cert: stamp-file GOLD 2B97-4AA3-6E26-72E3
/// @file
/// Unit conversions of the storage adapters.
#pragma once

#include <cstdint>

namespace storage_shell {

/// Milliseconds in one second.
inline constexpr std::uint64_t kMillisPerSecond = 1000;

/// Microseconds in one millisecond.
inline constexpr std::int64_t kMicrosPerMilli = 1000;

/// Where the volume is mounted.
inline constexpr char kMountPath[] = "/storage";
/// Directory of the slides, the only files of the volume.
inline constexpr char kSlidesPath[] = "/storage/slides";
/// Permissions of the directory; the filesystem keeps none.
inline constexpr unsigned kDirectoryMode = 0775;

}  // namespace storage_shell
