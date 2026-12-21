// uses-cert: stamp-file GOLD 6FC2-C347-ECB8-23BE
/// @file
/// The sequence that brings a saved station back.
#pragma once

#include <cstdint>
#include <expected>

#include "api/port_failure.hpp"
#include "api/station_recall.hpp"
#include "api/tuner_control.hpp"
#include "svc/station.hpp"

namespace api {

/// Why a saved station could not be recalled.
enum class RecallFailure : std::uint8_t {
    /// The tuner is absent or not ready.
    TunerUnavailable,
    /// The analog supply is off.
    AnalogOff,
    /// The tuner chip has not started.
    NotBooted,
    /// The tuner did not tune or play it for any other reason.
    TuneFailed,
    /// The change could not be stored.
    StoreFailed
};

/// Recalls a saved station: one tune for FM; for DAB a tune, then a play
/// when the station names its service and component. A failed tune plays
/// nothing; a failed play leaves the tuner on the ensemble.
///
/// The two calls are each bounded by kPortReplyTimeoutMs: at worst a recall
/// takes twice that.
// uses-cert: stamp GOLD 4F30-0958-1F00-511A
class StationRecaller final {
public:
    /// Uses the tuner, which must outlive the recaller.
    // uses-cert: stamp GOLD 7B42-6D32-2180-686C
    explicit StationRecaller(ITunerControl &tuner) noexcept : tuner_(tuner) {}

    /// Recalls one station.
    [[nodiscard]] std::expected<void, RecallFailure> recall(
        const svc::Station &station);

private:
    [[nodiscard]] std::expected<void, PortFailure> perform(
        const StationRecall &recall);

    ITunerControl &tuner_;
};

}  // namespace api
