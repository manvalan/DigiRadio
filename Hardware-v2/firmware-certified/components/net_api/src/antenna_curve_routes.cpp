// uses-cert: stamp-file GOLD AF2D-B760-7D9C-D5D3
/// @file
/// The curve as a calibration job: bodies over the port.

#include "api/antenna_curve_routes.hpp"

#include "api/curve_codec.hpp"
#include "api/curve_keys.hpp"
#include "api/status_answers.hpp"

namespace api {

// uses-cert: stamp GOLD 4B63-E396-242D-CB00
std::expected<std::string, JobFailure> AntennaCurveJob::read() const
{
    return port_.snapshot().transform(serializeCurve);
}

// uses-cert: stamp GOLD 7CF0-821D-AC89-A464
std::expected<void, JobFailure> AntennaCurveJob::start(std::string_view body)
{
    const auto channels = parseCurveRequest(body);
    if (!channels) {
        return std::unexpected(JobFailure::InvalidBody);
    }
    return port_.start(*channels);
}

// uses-cert: stamp GOLD 9392-4328-EFB7-F8EA
std::expected<std::string, JobFailure> CurveCommand::run()
{
    switch (action_) {
        case CurveAction::Cancel:
            return port_.cancel().transform(
                [] { return statusAnswer(tokens::kCancelled); });
        case CurveAction::Apply:
            return port_.apply().transform(serializeInUse);
        default:
            return port_.factory().transform(serializeInUse);
    }
}

}  // namespace api
