// uses-cert: stamp-file GOLD 784A-B3E4-E36B-06E3
/// @file
/// Member and value names of the "recovery" health section.
#pragma once

namespace boot {

/// Name of the section.
constexpr char kRecoverySectionName[] = "recovery";

/// Member with the state of the return to the safe image.
constexpr char kRecoverySafeReturnField[] = "safe_return";

/// Member with the boots that followed a brownout.
constexpr char kRecoveryBrownoutCountField[] = "brownout_count";

/// No return to the safe image failed.
constexpr char kRecoverySafeReturnOk[] = "ok";

/// A return to the safe image failed.
constexpr char kRecoverySafeReturnFailed[] = "failed";

/// The safe image is needed and cannot be had: the board is in minimal mode.
constexpr char kRecoverySafeReturnMinimal[] = "minimal_mode";

/// Members with the installation of the recovery image.
constexpr char kRecoveryStageField[] = "stage";
constexpr char kRecoveryLastField[] = "last";
constexpr char kRecoverySlotField[] = "slot";

/// The stage before the installer has moved.
constexpr char kRecoveryStageIdle[] = "idle";

/// The slot before it has been read.
constexpr char kRecoverySlotUnknown[] = "unknown";

}  // namespace boot
