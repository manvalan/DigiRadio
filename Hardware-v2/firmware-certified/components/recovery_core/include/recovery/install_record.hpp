// uses-cert: stamp-file GOLD A7FD-BCCC-6C46-D723
/// @file
/// What is remembered of an installation across restarts.
#pragma once

#include <cstdint>

#include "core/bounded.hpp"
#include "core/ids.hpp"
#include "recovery/recovery_constants.hpp"

namespace recovery {

/// The tries spent on one digest.
using InstallAttempts = core::Bounded<std::uint8_t, InstallAttemptsRange>;

/// Where an installation is. In the record of a try that has not ended,
/// Verified says the slot is untouched and Erasing that it was touched.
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
    /// Every try failed.
    Failed
};

/// The record of the installation of one digest.
// uses-cert: stamp GOLD 8B29-F1E5-A358-ADBF
struct InstallRecord {
    /// The image being installed.
    core::Sha256Digest digest;
    /// Tries spent on it.
    InstallAttempts attempts;
    /// Where the last try is.
    InstallStage stage;
};

}  // namespace recovery
