// uses-cert: stamp-file GOLD 1DD7-C714-D63C-FAF7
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

/// Member telling, as true or false, whether the board is about to reboot.
constexpr char kRecoveryRestartPendingField[] = "restart_pending";

/// Member with the reason of the last switch to the safe image.
constexpr char kRecoveryLastSwitchField[] = "last_switch";

/// No switch was ever noted.
constexpr char kRecoveryNoSwitch[] = "none";

/// The note of the last switch cannot be read.
constexpr char kRecoveryUnknownSwitch[] = "unknown";

/// No return to the safe image failed.
constexpr char kRecoverySafeReturnOk[] = "ok";

/// A return to the safe image failed.
constexpr char kRecoverySafeReturnFailed[] = "failed";

/// The safe image is needed and cannot be had: the board is in minimal mode.
constexpr char kRecoverySafeReturnMinimal[] = "minimal_mode";

}  // namespace boot
