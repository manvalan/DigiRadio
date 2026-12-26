// uses-cert: stamp-file GOLD 30C7-54C4-63A8-FF0C
/// @file
/// What is remembered of an installation across restarts.
#pragma once

#include <cstdint>
#include <optional>

#include "boot/install_status.hpp"
#include "core/bounded.hpp"
#include "core/ids.hpp"
#include "recovery/recovery_constants.hpp"
#include "recovery/recovery_entry.hpp"

namespace recovery {

/// The tries spent on one digest.
using InstallAttempts = core::Bounded<std::uint8_t, InstallAttemptsRange>;

/// Where an installation is, as the health card names it too.
using InstallStage = boot::InstallStage;

/// The file a slot held before its first erase.
// uses-cert: stamp GOLD C10F-2B5D-8B27-4B31
struct OldImage {
    /// Bytes of the file.
    ImageSize size;
    /// SHA-256 of the file.
    core::Sha256Digest digest;
};

/// The record of the installation of one digest.
// uses-cert: stamp GOLD 1507-5121-B792-F8D9
struct InstallRecord {
    /// The image being installed.
    core::Sha256Digest digest;
    /// Tries spent on it.
    InstallAttempts attempts;
    /// Where the last try is.
    InstallStage stage;
    /// What the slot held before it was touched, if it held an image.
    std::optional<OldImage> previous = std::nullopt;
};

}  // namespace recovery
