// uses-cert: stamp-file GOLD A0FD-F13C-F6B6-CBD1
/// @file
/// What happened to the stored profiles.
#pragma once

#include <cstdint>

namespace svc {

/// What the last load found.
enum class ProfileLoad : std::uint8_t {
    NotLoaded,
    Loaded,
    Empty,
    Corrupt,
    UnknownVersion,
    ReadFailed,
};

/// How the last write went.
enum class ProfileWrite : std::uint8_t { None, Written, Failed };

/// The last load and the last write.
// uses-cert: stamp GOLD B2E7-7891-D93E-DF6B
struct ProfileStatus {
    /// Of the last load.
    ProfileLoad load = ProfileLoad::NotLoaded;
    /// Of the last write.
    ProfileWrite write = ProfileWrite::None;
};

/// Why the stored profiles were not taken.
enum class ProfileLoadError : std::uint8_t {
    ReadFailed,
    Corrupt,
    UnknownVersion,
};

/// Why a profile was not recorded.
enum class ProfileBookError : std::uint8_t { ReadOnly };

}  // namespace svc
