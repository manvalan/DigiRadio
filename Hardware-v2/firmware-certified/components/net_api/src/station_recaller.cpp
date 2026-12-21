// uses-cert: stamp-file GOLD 8FEA-8E9B-FDE3-6C52
/// @file
/// The recall: tune, then play.

#include "api/station_recaller.hpp"

namespace api {

namespace {

/// What a failure of the tuner means for the recall.
// uses-cert: stamp GOLD AC72-DE86-B4FA-7E9D
RecallFailure recallFailureOf(PortFailure failure)
{
    switch (failure) {
    case PortFailure::Unavailable:
        return RecallFailure::TunerUnavailable;
    case PortFailure::AnalogOff:
        return RecallFailure::AnalogOff;
    case PortFailure::NotBooted:
        return RecallFailure::NotBooted;
    case PortFailure::StoreFailed:
        return RecallFailure::StoreFailed;
    default:
        return RecallFailure::TuneFailed;
    }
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
