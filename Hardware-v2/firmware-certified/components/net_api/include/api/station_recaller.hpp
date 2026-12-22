// uses-cert: stamp-file GOLD F3E9-99FA-38D9-6B26
/// @file
/// The sequence that brings a saved station back.
#pragma once

#include <cstdint>
#include <expected>
#include <variant>

#include "api/port_failure.hpp"
#include "api/station_recall.hpp"
#include "api/stored_audio_profile.hpp"
#include "api/tuner_control.hpp"
#include "svc/last_station.hpp"
#include "svc/station.hpp"

namespace api {

/// The step of a recall, in the order they run.
enum class RecallStep : std::uint8_t {
    /// The tuner tunes the station.
    Tune,
    /// The tuner plays the DAB service.
    Play,
    /// The saved audio profile is applied again.
    Reapply,
    /// The station becomes the last one.
    Remember
};

/// What the port of a step answered: PortFailure for the tuner and the
/// profile, PlaybackError for the last station.
using RecallCause = std::variant<PortFailure, svc::PlaybackError>;

/// Why a saved station could not be recalled: the step and its cause.
// uses-cert: stamp GOLD 7AC7-B178-A4DD-75DE
struct RecallFailure {
    /// The step that failed; no later step ran.
    RecallStep step;
    /// What its port answered.
    RecallCause cause;

    /// Equal when the step and the cause are equal.
    [[nodiscard]] bool operator==(const RecallFailure &) const = default;
};

/// Recalls a saved station in the legacy order: tune; play, for a DAB
/// station that names its service and component; apply the saved audio
/// profile again; remember the station as the last one. A failed step ends
/// the recall: a failed play leaves the tuner on the ensemble.
///
/// The tuner and profile calls are each bounded by kPortReplyTimeoutMs: at
/// worst a recall waits for three of them.
// uses-cert: stamp GOLD 8773-B947-A231-4D6A
class StationRecaller final {
public:
    /// Uses the ports, which must outlive the recaller.
    // uses-cert: stamp GOLD 1228-E0BC-3E01-3B82
    StationRecaller(ITunerControl &tuner, IStoredAudioProfile &profile,
        svc::ILastStation &last) noexcept
        : tuner_(tuner), profile_(profile), last_(last)
    {
    }

    /// Recalls one station.
    [[nodiscard]] std::expected<void, RecallFailure> recall(
        const svc::Station &station);

private:
    [[nodiscard]] std::expected<void, RecallFailure> perform(
        const StationRecall &recall);
    [[nodiscard]] std::expected<void, RecallFailure> keep(
        const svc::TuneTarget &target);

    ITunerControl &tuner_;
    IStoredAudioProfile &profile_;
    svc::ILastStation &last_;
};

}  // namespace api
