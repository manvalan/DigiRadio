// uses-cert: stamp-file GOLD 9178-7196-BC1D-84FB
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
// uses-cert: stamp GOLD A763-AB32-A263-0D2C
std::string_view reasonOf(svc::SyncRefusal refusal)
{
    return refusal == svc::SyncRefusal::BetterSourceActive
               ? tokens::kBetterSource
               : tokens::kRejected;
}

}  // namespace

// uses-cert: stamp GOLD 59D1-8D2B-791A-B484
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

// uses-cert: stamp GOLD 8357-89BB-5465-9455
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

// uses-cert: stamp GOLD F6A5-3FF3-36BC-C6F3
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
