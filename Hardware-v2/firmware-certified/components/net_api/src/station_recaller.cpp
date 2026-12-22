// uses-cert: stamp-file GOLD CFFA-230C-9768-585C
/// @file
/// The recall: tune, play, saved profile, last station.

#include "api/station_recaller.hpp"

namespace api {

namespace {

/// The failure of a step with what its port answered.
// uses-cert: stamp GOLD E426-A354-52A3-9EA6
std::unexpected<RecallFailure> failedAt(RecallStep step, RecallCause cause)
{
    return std::unexpected(RecallFailure{step, cause});
}

}  // namespace

// uses-cert: stamp GOLD 2A55-7792-8E32-D5E3
std::expected<void, RecallFailure> StationRecaller::recall(
    const svc::Station &station)
{
    const svc::TuneTarget target = station.tuneTarget();
    if (const auto done = perform(recallOf(target)); !done) {
        return done;
    }
    return keep(target);
}

// uses-cert: stamp GOLD 37D7-2A30-59AE-F483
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

// uses-cert: stamp GOLD D6F0-A030-C4B2-94D2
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
