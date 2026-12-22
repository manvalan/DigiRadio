// uses-cert: stamp-file GOLD F6CA-A331-9E8E-B245
/// @file
/// What a seek or a scan is asked and how it stands.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include "core/bounded.hpp"
#include "core/point.hpp"
#include "radio/band.hpp"
#include "radio/scan_constants.hpp"
#include "radio/seek_types.hpp"
#include "radio/station_text.hpp"

namespace radio {

/// The kind of a long operation.
enum class ScanKind : std::uint8_t {
    /// To the next station.
    Seek,
    /// Until a station with a name.
    Find,
    /// The whole band, as a list of stations.
    Full,
    /// The whole band, as measured points.
    Spectrum,
};

/// What one turn of a job did.
enum class ScanStep : std::uint8_t {
    /// There is more to do.
    Continue,
    /// It ended with all it looked for.
    Done,
    /// Its time ran out: the results are partial.
    Partial,
    /// It failed.
    Failed,
};

/// What step() answers: the certifier reads a Status as an outcome of
/// the command, not as a query.
using StepStatus = ScanStep;

/// Whether the radio is scanning.
enum class ScanActivity : std::uint8_t {
    /// It is not.
    Idle,
    /// It is: the task must give it turns.
    Running,
};

/// The published state of the last operation.
enum class ScanState : std::uint8_t {
    /// None since the start.
    Idle,
    /// Under way.
    Running,
    /// Ended.
    Done,
    /// Ended by a failure or a cancellation.
    Failed,
};

/// Whether the results have all there was.
enum class ScanCompleteness : std::uint8_t {
    /// They do.
    Complete,
    /// Time or room ran out.
    Incomplete,
};

/// The accepted counts of entries or channels to examine.
// uses-cert: stamp GOLD ECAE-AE5F-35FC-624E
struct ScanLimitRange {
    static constexpr std::uint8_t kMin = kScanLimitMin;
    static constexpr std::uint8_t kMax = kScanLimitMax;
};

/// Most entries or channels a search examines.
using ScanStepLimit = core::Bounded<std::uint8_t, ScanLimitRange>;

/// A valid request.
// uses-cert: stamp GOLD 0F61-1A85-3D66-1E7B
struct ScanRequest {
    /// What to do.
    ScanKind kind{ScanKind::Full};
    /// On which band.
    Band band{Band::Fm};
    /// Way of a seek.
    SeekWay way{SeekWay::Up};
    /// Name a Find looks for; empty takes the first station.
    StationText name{};
    /// Most entries or channels a Find examines.
    ScanStepLimit limit{ScanStepLimit::fixed(kScanDefaultFmSteps)};
    /// Time the job may take.
    core::Delay<core::ms> budget{0};
};

/// The end of the time of a job.
// uses-cert: stamp GOLD F8DC-8C6B-91C9-791C
struct ScanBudget {
    /// The instant it ends.
    core::Instant<core::ms> until{core::Delay<core::ms>{0}};

    /// Whether the time is over at this instant.
    // uses-cert: stamp GOLD 644B-3566-CBBF-8088
    [[nodiscard]] bool isSpent(core::Instant<core::ms> now) const noexcept
    {
        return now >= until;
    }
};

/// How far a job went.
// uses-cert: stamp GOLD AD1B-D2B4-1FF6-9DB3
struct ScanTally {
    /// Stations or channels examined.
    std::size_t steps{0};
    /// Place in the list of the station a Find stopped on.
    std::optional<std::size_t> match{};
};

/// The end of a job.
// uses-cert: stamp GOLD 43AC-6EFD-99FA-F02A
struct ScanOutcome {
    /// Done or Failed.
    ScanState state{ScanState::Done};
    /// Whether the results are all.
    ScanCompleteness completeness{ScanCompleteness::Complete};
    /// How far it went.
    ScanTally tally{};
};

}  // namespace radio
