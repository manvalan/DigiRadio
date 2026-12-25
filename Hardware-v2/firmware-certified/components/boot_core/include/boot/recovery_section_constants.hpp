// uses-cert: stamp-file GOLD 529D-6B4C-35C1-5802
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

/// The words of the stages, in the order of boot::InstallStage.
constexpr auto kRecoveryStageNames = std::to_array<std::string_view>(
    {"idle", "fetching", "verified", "erasing", "writing", "sealing",
     "checking", "recording", "done", "failed", "restoring", "retrying"});

/// The words of the slot, in the order of boot::CardSlot.
constexpr auto kRecoverySlotNames = std::to_array<std::string_view>(
    {"unknown", "empty", "production", "safe"});

}  // namespace boot
