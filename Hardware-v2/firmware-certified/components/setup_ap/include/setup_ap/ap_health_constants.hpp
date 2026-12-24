// uses-cert: stamp-file GOLD 9ED8-BD62-2A21-3AED
/// @file
/// Words of the health member of the access point.
#pragma once

#include <array>
#include <string_view>

namespace setup_ap {

/// Name of the member.
constexpr char kApSectionName[] = "setup_ap";

/// Member that says what the access point is doing.
constexpr char kApStateField[] = "state";

/// Member that says why the last opening failed.
constexpr char kApFaultField[] = "fault";

/// Words of the states, in the order of ApState.
constexpr auto kApStateWords =
    std::to_array<std::string_view>({"off", "on", "failed"});

/// Words of the faults, in the order of ApFault.
constexpr auto kApFaultWords =
    std::to_array<std::string_view>({"none", "no_secret", "radio"});

}  // namespace setup_ap
