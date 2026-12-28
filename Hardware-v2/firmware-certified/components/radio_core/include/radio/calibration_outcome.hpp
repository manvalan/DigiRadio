// uses-cert: stamp-file GOLD 1C48-678E-BF30-7EE4
/// @file
/// What a calibration command answers.
#pragma once

#include <cstdint>
#include <expected>
#include <variant>

#include "core/quantity.hpp"
#include "radio/crystal_resolver.hpp"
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
// uses-cert: stamp GOLD 3769-972C-5E97-CC13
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
// uses-cert: stamp GOLD 4F35-B3F8-5A0C-6F89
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
    std::expected<std::variant<CrystalProposal, ApplyReport, ResolvedCrystal>,
                  XtalError>;

}  // namespace radio
