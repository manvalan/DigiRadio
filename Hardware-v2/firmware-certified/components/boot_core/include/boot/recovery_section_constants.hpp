// uses-cert: stamp-file GOLD 3622-776A-942E-E8A7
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

/// No return to the safe image failed.
constexpr char kRecoverySafeReturnOk[] = "ok";

/// A return to the safe image failed.
constexpr char kRecoverySafeReturnFailed[] = "failed";

/// The safe image is needed and cannot be had: the board is in minimal mode.
constexpr char kRecoverySafeReturnMinimal[] = "minimal_mode";

}  // namespace boot
