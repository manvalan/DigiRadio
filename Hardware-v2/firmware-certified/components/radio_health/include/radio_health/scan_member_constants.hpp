// uses-cert: stamp-file GOLD 2DD6-E764-AC70-19BB
/// @file
/// Names of the members and values of the "scan" object.
#pragma once

#include <array>
#include <string_view>
#include <utility>

#include "radio/scan_types.hpp"

namespace radio_health {

/// Name of the part of "radio_extra" that holds the last scan.
constexpr char kScanSectionName[] = "scan";

/// Members: the state, what ran, how long it took and whether the lists
/// have all there was.
constexpr char kScanStateField[] = "state";
constexpr char kScanKindField[] = "kind";
constexpr char kScanMsField[] = "ms";
constexpr char kScanCompleteField[] = "complete";

/// The last command the chip refused, present only after one: its channel
/// in kHz, its opcode and the error.
constexpr char kScanFaultField[] = "fault";
constexpr char kScanFaultKhzField[] = "khz";
constexpr char kScanFaultCommandField[] = "cmd";
constexpr char kScanFaultErrorField[] = "error";

/// Names of ScanState, in order.
constexpr auto kScanStateNames = std::to_array<std::string_view>(
    {"idle", "running", "done", "failed"});

/// Names of ScanKind, in order.
constexpr auto kScanKindNames = std::to_array<std::string_view>(
    {"seek", "find", "full", "spectrum", "curve", "crystal"});

static_assert(kScanKindNames.size() ==
                  std::to_underlying(radio::ScanKind::Crystal) + 1,
              "every ScanKind needs exactly one name");

}  // namespace radio_health
