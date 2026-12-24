// uses-cert: stamp-file GOLD 2BBE-D4FC-5CE6-38C4
/// @file
/// The names of the installation in the health card.
#pragma once

#include <array>
#include <string_view>

#include "boot/recovery_section_constants.hpp"

namespace recovery_shell {

/// Names of the stages, in the order of recovery::InstallStage.
constexpr auto kStageNames = std::to_array<std::string_view>(
    {boot::kRecoveryStageIdle, "fetching", "verified", "erasing", "writing",
     "sealing", "checking", "recording", "done", "failed",
     "restoring", "retrying"});

/// Names of the refusals, in the order of recovery::InstallRefusal.
constexpr auto kRefusalNames = std::to_array<std::string_view>(
    {"bad_url", "bad_version", "bad_digest", "bad_size", "too_big",
     "not_listed", "not_confirmed", "audio_on", "ota_busy", "power_low",
     "no_network", "safe_switch", "already_installed",
     "attempts_exhausted", "target_production", "target_running",
     "retry_later", "download", "digest", "not_app", "no_image_digest",
     "not_safe", "flash", "record", "backup"});

/// Names of the slot contents, in the order of boot::SlotContent.
constexpr auto kSlotNames =
    std::to_array<std::string_view>({"empty", "production", "safe"});

}  // namespace recovery_shell
