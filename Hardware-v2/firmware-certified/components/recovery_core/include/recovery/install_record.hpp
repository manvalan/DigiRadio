// uses-cert: stamp-file GOLD 2CCC-5DA6-3CFD-8575
/// @file
/// What is remembered of an installation across restarts.
#pragma once

#include <cstdint>
#include <optional>

#include "core/bounded.hpp"
#include "core/ids.hpp"
#include "recovery/recovery_constants.hpp"
#include "recovery/recovery_entry.hpp"

namespace recovery {

/// The tries spent on one digest.
using InstallAttempts = core::Bounded<std::uint8_t, InstallAttemptsRange>;

/// Where an installation is. In the record of a try that has not ended,
/// Verified says the slot is untouched and Erasing that it was touched.
/// Restoring and Retrying are never recorded.
enum class InstallStage : std::uint8_t {
    /// Nothing started.
    Idle,
    /// The image is being downloaded.
    Fetching,
    /// The downloaded image passed every check.
    Verified,
    /// The slot is being erased.
    Erasing,
    /// The image is being written after its first sector.
    Writing,
    /// The first sector is being written.
    Sealing,
    /// The slot is being read back.
    Checking,
    /// The slot read back right; the record says so next.
    Recording,
    /// The slot holds the image.
    Done,
    /// Every try failed; the slot holds what it held before.
    Failed,
    /// The old image is being written back after the last try.
    Restoring,
    /// The slot is touched: another try comes after a wait.
    Retrying
};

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
