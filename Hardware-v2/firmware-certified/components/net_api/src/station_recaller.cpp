// uses-cert: stamp-file GOLD ED7B-43AE-F24E-5587
/// @file
/// The recall: tune, then play.

#include "api/station_recaller.hpp"

namespace api {

namespace {

/// What a failure of the tuner means for the recall.
// uses-cert: stamp GOLD DC4D-97C6-73EA-3F87
RecallFailure recallFailureOf(PortFailure failure)
{
    return failure == PortFailure::StoreFailed ? RecallFailure::StoreFailed
                                               : RecallFailure::TuneFailed;
}

}  // namespace

// uses-cert: stamp GOLD 24C5-664F-0AA6-433B
std::expected<void, RecallFailure> StationRecaller::recall(
    const svc::Station &station)
{
    const auto done = perform(recallOf(station.tuneTarget()));
    if (!done) {
        return std::unexpected(recallFailureOf(done.error()));
    }
    return {};
}

// uses-cert: stamp GOLD F861-4AD4-5C27-9698
std::expected<void, PortFailure> StationRecaller::perform(
    const StationRecall &recall)
{
    const auto tuned = tuner_.tune(recall.tune);
    if (!tuned) {
        return std::unexpected(tuned.error());
    }
    if (!recall.play) {
        return {};
    }
    return tuner_.play(*recall.play);
}

}  // namespace api
