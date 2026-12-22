// uses-cert: stamp-file GOLD 9772-7E7C-4297-49B7
/// @file
/// What a calibration command answers.
#pragma once

#include <cstdint>
#include <expected>
#include <variant>

#include "core/quantity.hpp"
#include "radio/crystal_types.hpp"
#include "radio/xtal_error.hpp"

namespace radio {

/// Stations a measure used.
enum class StationCount : std::uint8_t {
    /// One.
    One,
    /// Two, which agreed.
    Two,
};

/// Whether the proposal differs from the values in use.
enum class ProposalKind : std::uint8_t {
    /// Applying it changes something.
    Changes,
    /// The error is within the band that is left alone.
    Unchanged,
};

/// Whether the values were stored.
enum class PersistOutcome : std::uint8_t {
    /// In NVS.
    Persisted,
    /// Not stored: they last until the restart.
    NotPersisted,
};

/// Whether what played before is back.
enum class RestoreOutcome : std::uint8_t {
    /// It plays again.
    Restored,
    /// It could not be brought back.
    Failed,
    /// Nothing was tuned.
    NothingToRestore,
};

/// The answer of a measure.
// uses-cert: stamp GOLD EE69-7BCC-7C03-E4D1
struct CrystalProposal {
    /// The values proposed.
    PowerUpParams proposed;
    /// The measured error.
    core::Deviation<core::ppm> measured;
    /// Whether they differ from the values in use.
    ProposalKind kind;
    /// Stations used.
    StationCount stations;
    /// What happened to what played.
    RestoreOutcome restore;
};

/// The answer of an application.
// uses-cert: stamp GOLD E3D4-7D8E-B593-7263
struct ApplyReport {
    /// The values now in use.
    PowerUpParams applied;
    /// Whether they were stored.
    PersistOutcome persisted;
    /// What happened to what played.
    RestoreOutcome restore;
};

/// The answer of a calibration command.
using CalibrationOutcome =
    std::expected<std::variant<CrystalProposal, ApplyReport>, XtalError>;

}  // namespace radio
