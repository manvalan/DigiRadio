// uses-cert: stamp-file GOLD 9B55-1AEB-AA3C-9B4C
/// @file
/// Member and value names of the "recovery" health section.
#pragma once

#include <array>
#include <string_view>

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

/// Value when the stack is down and there is no safe image to leave for.
constexpr char kRecoverySafeReturnMissing[] = "safe_missing";

/// Members with the installation of the recovery image.
constexpr char kRecoveryStageField[] = "stage";
constexpr char kRecoveryLastField[] = "last";
constexpr char kRecoverySlotField[] = "slot";

/// The words of the stages, in the order of boot::InstallStage.
constexpr auto kRecoveryStageNames = std::to_array<std::string_view>(
    {"idle", "fetching", "verified", "erasing", "writing", "sealing",
     "checking", "recording", "done", "failed", "restoring", "retrying"});

/// The words of the slot, in the order of boot::CardSlot.
constexpr auto kRecoverySlotNames = std::to_array<std::string_view>(
    {"unknown", "empty", "production", "safe"});

}  // namespace boot
