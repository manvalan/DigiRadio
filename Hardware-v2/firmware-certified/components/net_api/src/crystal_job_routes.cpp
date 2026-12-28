// uses-cert: stamp-file GOLD 712B-B40A-EF81-DE38
/// @file
/// The crystal job as a calibration job: bodies over the port.

#include "api/crystal_job_routes.hpp"

#include "api/crystal_job_codec.hpp"
#include "api/curve_keys.hpp"
#include "api/status_answers.hpp"

namespace api {

// uses-cert: stamp GOLD 1B31-6701-2846-1B84
std::expected<std::string, JobFailure> CrystalJobRoute::read() const
{
    return port_.snapshot().transform(serializeCrystalJob);
}

// uses-cert: stamp GOLD DCA2-0B29-9228-4F70
std::expected<void, JobFailure> CrystalJobRoute::start(std::string_view body)
{
    const auto request = parseCrystalJobRequest(body);
    if (!request) {
        return std::unexpected(bodyFailureOf(request.error()));
    }
    return port_.start(*request);
}

// uses-cert: stamp GOLD 46BB-2E64-EC3F-9420
std::expected<std::string, JobFailure> CrystalCommand::run()
{
    if (action_ == CrystalAction::Cancel) {
        return port_.cancel().transform(
            [] { return statusAnswer(tokens::kCancelled); });
    }
    return port_.factory().transform(serializeCrystalInUse);
}

}  // namespace api
