// uses-cert: stamp-file GOLD CF73-4311-E296-E406
/// @file
/// What the first copy of the images to U3 did, as the health reads it.
#pragma once

#include <cstdint>

namespace radio {

/// What a run of the first copy to U3 did.
enum class MirrorOutcome : std::uint8_t {
    /// The copy has not run yet: the volume is not mounted so far.
    Pending,
    /// The file was written and read back whole.
    Copied,
    /// The file already holds the header and the size of the store.
    AlreadyThere,
    /// The internal store is not valid: nothing to copy.
    NoSource,
    /// No volume is mounted.
    NotMounted,
    /// An update runs: nothing is written.
    OtaRunning,
    /// The battery is low: nothing is written.
    BatteryLow,
    /// The copy failed; the old file, if any, is left.
    Failed,
};

/// The outcome of the first copy, read from any task.
// uses-cert: stamp GOLD 2A40-E95D-A9F6-6C55
class IMirrorReport {
public:
    /// Lets the concrete copy release its resources.
    virtual ~IMirrorReport() = default;

    /// What the last run did; Pending before the first.
    [[nodiscard]] virtual MirrorOutcome outcome() const noexcept = 0;
};

}  // namespace radio
