// uses-cert: stamp-file GOLD CB5F-ECD6-FE62-8A5B
/// @file
/// What a seek or a scan is asked and how it stands.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include "core/bounded.hpp"
#include "core/point.hpp"
#include "radio/band.hpp"
#include "radio/crystal_job_types.hpp"
#include "radio/dab_channel_set.hpp"
#include "radio/radio_error.hpp"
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
    /// The RSSI of DAB channels against the antenna capacitor.
    AntennaCurve,
    /// The error of the crystal on FM stations.
    Crystal,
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
// uses-cert: stamp GOLD 156B-4880-A254-C20E
struct ScanLimitRange {
    static constexpr std::uint8_t kMin = kScanLimitMin;
    static constexpr std::uint8_t kMax = kScanLimitMax;
};

/// Most entries or channels a search examines.
using ScanStepLimit = core::Bounded<std::uint8_t, ScanLimitRange>;

/// What a calibration job works on.
// uses-cert: stamp GOLD 6616-D125-1BFF-C952
struct JobTargets {
    /// The channels of an AntennaCurve.
    DabChannelSet channels{};
    /// The stations of a Crystal job.
    std::optional<CrystalJobRequest> crystal{};
};

/// A valid request.
// uses-cert: stamp GOLD 252B-6454-61CE-8EEE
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
    /// What a calibration job works on.
    JobTargets targets{};
};

/// The end of the time of a job.
// uses-cert: stamp GOLD F55E-8EAD-B0C8-5B8E
struct ScanBudget {
    /// The instant it ends.
    core::Instant<core::ms> until{core::Delay<core::ms>{0}};

    /// Whether the time is over at this instant.
    // uses-cert: stamp GOLD 333D-67B6-F959-A929
    [[nodiscard]] bool isSpent(core::Instant<core::ms> now) const noexcept
    {
        return now >= until;
    }
};

/// A command the chip refused during a scan, which skipped its channel:
/// the board trials read it from the health to name what fails.
// uses-cert: stamp GOLD D3DF-6E62-7CB2-EA23
struct ScanFault {
    /// The channel: the one tuned, or the one a seek started from.
    core::Frequency<core::kHz> frequency{0};
    /// Opcode of the command (AN649).
    std::uint8_t command{0};
    /// What the chip answered.
    RadioError error{RadioError::CommandRejected};
};

/// How far a job went.
// uses-cert: stamp GOLD 4AB7-672B-E1F8-3D47
struct ScanTally {
    /// Stations or channels examined.
    std::size_t steps{0};
    /// Channels skipped because the chip refused a command on them.
    std::size_t skipped{0};
    /// The last refusal, when there was one.
    std::optional<ScanFault> fault{};
    /// Place in the list of the station a Find stopped on.
    std::optional<std::size_t> match{};
    /// Channels an antenna curve dropped: the chip refused one of their
    /// points twice. The curve is whole without them.
    DabChannelSet dropped{};
};

/// The end of a job.
// uses-cert: stamp GOLD B4A7-84E5-6C8F-D7C9
struct ScanOutcome {
    /// Done or Failed.
    ScanState state{ScanState::Done};
    /// Whether the results are all.
    ScanCompleteness completeness{ScanCompleteness::Complete};
    /// How far it went.
    ScanTally tally{};
};

}  // namespace radio
