// uses-cert: stamp-file GOLD 44E8-0CB7-C475-AD5D
/// @file
/// The recall: tune, play, saved profile, last station.

#include "api/station_recaller.hpp"

namespace api {

namespace {

/// The failure of a step with what its port answered.
// uses-cert: stamp GOLD EE0F-D964-3457-D8EE
std::unexpected<RecallFailure> failedAt(RecallStep step, RecallCause cause)
{
    return std::unexpected(RecallFailure{step, cause});
}

}  // namespace

// uses-cert: stamp GOLD 5B84-A71A-6178-E0AC
std::expected<void, RecallFailure> StationRecaller::recall(
    const svc::Station &station)
{
    const svc::TuneTarget target = station.tuneTarget();
    if (const auto done = perform(recallOf(target)); !done) {
        return done;
    }
    return keep(target);
}

// uses-cert: stamp GOLD 5242-06E5-CFAE-32CB
std::expected<void, RecallFailure> StationRecaller::perform(
    const StationRecall &recall)
{
    if (const auto tuned = tuner_.tune(recall.tune); !tuned) {
        return failedAt(RecallStep::Tune, tuned.error());
    }
    if (!recall.play) {
        return {};
    }
    if (const auto played = tuner_.play(*recall.play); !played) {
        return failedAt(RecallStep::Play, played.error());
    }
    return {};
}

// uses-cert: stamp GOLD DC77-946C-F2D2-2001
std::expected<void, RecallFailure> StationRecaller::keep(
    const svc::TuneTarget &target)
{
    if (const auto applied = profile_.reapply(); !applied) {
        return failedAt(RecallStep::Reapply, applied.error());
    }
    if (const auto kept = last_.remember(target); !kept) {
        return failedAt(RecallStep::Remember, kept.error());
    }
    return {};
}

}  // namespace api
