// uses-cert: stamp-file GOLD 5879-867E-E7E7-5D75
/// @file
/// What the radio task can be asked about the long operations.
#pragma once

#include <type_traits>

#include "radio/scan_types.hpp"

namespace radio::command {

/// Start a seek or a scan.
// uses-cert: stamp GOLD F4B0-CD4B-49F2-34C2
struct StartScan {
    /// What to do.
    ScanRequest request;
};

/// Stop the operation under way, giving back what played.
// uses-cert: stamp GOLD 6B8D-2190-5DE9-BB75
struct CancelScan {};

/// Give the operation under way its next turn.
// uses-cert: stamp GOLD 5A2B-2569-B74D-9696
struct AdvanceScan {};

/// Whether a command type is one of these.
template <typename Command>
constexpr bool kIsScanCommand =
    std::is_same_v<Command, StartScan> ||
    std::is_same_v<Command, CancelScan> ||
    std::is_same_v<Command, AdvanceScan>;

}  // namespace radio::command
