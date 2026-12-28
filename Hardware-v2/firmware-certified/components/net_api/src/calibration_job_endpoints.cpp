// uses-cert: stamp-file GOLD E886-06AB-54BF-F346
/// @file
/// The job routes: gate, update, one call of the job, answer.

#include "api/calibration_job_endpoints.hpp"

#include <utility>

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

/// What a read serves.
constexpr Route kJobReadRoute{boot::HttpMethod::Get,
                              commands::CommandId::RadioRead};
/// What a write serves: it retunes the radio or writes the NVS.
constexpr Route kJobWriteRoute{boot::HttpMethod::Post,
                               commands::CommandId::RadioCalibrate};

/// The refusal of a write: method, command, then an update under way.
// uses-cert: stamp GOLD DE15-7A7B-3A4D-2606
std::optional<boot::HttpResponse> writeRefusal(
    const boot::HttpRequest& request, const JobRouteParts& parts)
{
    if (auto refusal = refusalOf(request, kJobWriteRoute, parts.gate)) {
        return refusal;
    }
    if (parts.update.inProgress()) {
        return forbiddenResponse();
    }
    return std::nullopt;
}

/// 200 with the body, or the answer to the failure.
// uses-cert: stamp GOLD B270-6515-057E-0F8E
boot::HttpResponse answerOf(std::expected<std::string, JobFailure> body)
{
    if (!body) {
        return jobFailureResponse(body.error());
    }
    return okResponse(std::move(*body));
}

}  // namespace

// uses-cert: stamp GOLD E642-5D34-BA68-2A0A
boot::HttpResponse CalibrationJobEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Post) {
        return start(request);
    }
    return read(request);
}

// uses-cert: stamp GOLD 2807-F851-37E5-6D63
boot::HttpResponse CalibrationJobEndpoint::read(
    const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kJobReadRoute, parts_.gate)) {
        return *refusal;
    }
    return answerOf(job_.read());
}

// uses-cert: stamp GOLD CE67-885F-95AA-2935
boot::HttpResponse CalibrationJobEndpoint::start(
    const boot::HttpRequest& request)
{
    if (const auto refusal = writeRefusal(request, parts_)) {
        return *refusal;
    }
    const auto started = job_.start(request.body);
    if (!started) {
        return jobFailureResponse(started.error());
    }
    return {boot::HttpStatus::Accepted, statusAnswer(tokens::kStarted)};
}

// uses-cert: stamp GOLD C44F-8E25-8257-5F61
boot::HttpResponse JobCommandEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = writeRefusal(request, parts_)) {
        return *refusal;
    }
    return answerOf(command_.run());
}

}  // namespace api
