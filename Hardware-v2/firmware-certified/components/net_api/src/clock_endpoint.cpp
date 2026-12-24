// uses-cert: stamp-file GOLD 1905-FB76-FF52-49CD
/// @file
/// The clock of the device over HTTP.

#include "api/clock_endpoint.hpp"

#include "api/clock_codec.hpp"
#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

/// The reason of a sample the clock did not take.
// uses-cert: stamp GOLD E62A-6A51-B744-001D
std::string_view reasonOf(svc::SyncRefusal refusal)
{
    return refusal == svc::SyncRefusal::BetterSourceActive
               ? tokens::kBetterSource
               : tokens::kRejected;
}

}  // namespace

// uses-cert: stamp GOLD 3E8B-4E79-C72D-0DD8
boot::HttpResponse ClockEndpoint::handle(const boot::HttpRequest& request)
{
    const bool posting = request.method == boot::HttpMethod::Post;
    const Route route{
        posting ? boot::HttpMethod::Post : boot::HttpMethod::Get,
        posting ? commands::CommandId::ClockWrite
                : commands::CommandId::ClockRead};
    if (const auto refusal = refusalOf(request, route, gate_)) {
        return *refusal;
    }
    return posting ? offer(request.body) : report();
}

// uses-cert: stamp GOLD F900-C5B4-633F-0E89
boot::HttpResponse ClockEndpoint::report() const
{
    const core::Instant<core::ms> at = time_.now();
    ClockReport clock{view_.status(at), {}, {}};
    if (const auto utc = view_.utc(at)) {
        clock.utc = *utc;
    }
    if (const auto local = view_.now(at)) {
        clock.local = *local;
    }
    return okResponse(serializeClock(clock));
}

// uses-cert: stamp GOLD 4F70-09C5-BFF9-EA12
boot::HttpResponse ClockEndpoint::offer(std::string_view body)
{
    const auto utc = parseClockSet(body);
    if (!utc) {
        return requestErrorResponse(BodyRule::ByMember, utc.error());
    }
    const auto taken =
        sink_.offer({*utc, time_.now(), svc::TimeSource::App});
    if (!taken) {
        return boot::HttpResponse{boot::HttpStatus::Conflict,
                                  errorAnswer(reasonOf(taken.error()))};
    }
    return okResponse(statusAnswer(tokens::kOk));
}

}  // namespace api
