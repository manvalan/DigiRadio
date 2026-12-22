// uses-cert: stamp-file GOLD BCF9-F6DE-BD37-9904
/// @file
/// Words of the health part of the profiles. Each table is indexed by the
/// value of its enum.
#pragma once

#include <array>
#include <string_view>

namespace svc_shell {

/// Name of the part.
inline constexpr char kProfilesPartName[] = "profiles";

/// Fields of the part; short, to stay in its share.
inline constexpr char kProfileLoadField[] = "load";
inline constexpr char kProfileWriteField[] = "write";
inline constexpr char kProfileApplyField[] = "apply";

/// svc::ProfileLoad.
inline constexpr auto kProfileLoadWords = std::to_array<std::string_view>(
    {"not_loaded", "loaded", "empty", "corrupt", "unknown_version",
     "read_failed"});

/// svc::ProfileWrite.
inline constexpr auto kProfileWriteWords =
    std::to_array<std::string_view>({"none", "written", "failed"});

/// svc::ProfileApply.
inline constexpr auto kProfileApplyWords =
    std::to_array<std::string_view>({"none", "applied", "failed"});

}  // namespace svc_shell
