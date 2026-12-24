// uses-cert: stamp-file GOLD 46C8-400C-8473-BF99
/// @file
/// The names of the installation in the health card.
#pragma once

#include <array>
#include <string_view>

namespace recovery_shell {

/// Names of the refusals, in the order of recovery::InstallRefusal.
constexpr auto kRefusalNames = std::to_array<std::string_view>(
    {"bad_url", "bad_version", "bad_digest", "bad_size", "too_big",
     "not_listed", "not_confirmed", "audio_on", "ota_busy", "power_low",
     "no_network", "safe_switch", "already_installed",
     "attempts_exhausted", "target_production", "target_running",
     "retry_later", "download", "digest", "not_app", "no_image_digest",
     "not_safe", "flash", "record", "backup", "deadline"});

}  // namespace recovery_shell
