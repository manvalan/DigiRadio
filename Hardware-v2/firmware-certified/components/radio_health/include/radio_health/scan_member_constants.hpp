// uses-cert: stamp-file GOLD 1E36-8FBA-B2FF-B9D3
/// @file
/// Names of the members and values of the "scan" object.
#pragma once

#include <array>
#include <string_view>

namespace radio_health {

/// Name of the section, the member of the health card.
constexpr char kScanSectionName[] = "scan";

/// Members: the state, what ran, how long it took and whether the lists
/// have all there was.
constexpr char kScanStateField[] = "state";
constexpr char kScanKindField[] = "kind";
constexpr char kScanMsField[] = "ms";
constexpr char kScanCompleteField[] = "complete";

/// Names of ScanState, in order.
constexpr auto kScanStateNames = std::to_array<std::string_view>(
    {"idle", "running", "done", "failed"});

/// Names of ScanKind, in order.
constexpr auto kScanKindNames = std::to_array<std::string_view>(
    {"seek", "find", "full", "spectrum"});

}  // namespace radio_health
