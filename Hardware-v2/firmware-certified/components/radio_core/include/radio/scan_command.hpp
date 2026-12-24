// uses-cert: stamp-file GOLD 40D3-579D-10BE-D673
/// @file
/// What the radio task can be asked about the long operations.
#pragma once

#include <type_traits>

#include "radio/scan_types.hpp"

namespace radio::command {

/// Start a seek or a scan.
// uses-cert: stamp GOLD A8E3-BB08-7783-7C28
struct StartScan {
    /// What to do.
    ScanRequest request;
};

/// Stop the operation under way, giving back what played.
// uses-cert: stamp GOLD 01F3-B34D-5315-D9BC
struct CancelScan {};

/// Give the operation under way its next turn.
// uses-cert: stamp GOLD F749-D46B-FB68-1FDB
struct AdvanceScan {};

/// Whether a command type is one of these.
template <typename Command>
constexpr bool kIsScanCommand =
    std::is_same_v<Command, StartScan> ||
    std::is_same_v<Command, CancelScan> ||
    std::is_same_v<Command, AdvanceScan>;

}  // namespace radio::command
