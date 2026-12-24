// uses-cert: stamp-file GOLD 40C7-0573-D483-B675
/// @file
/// The empty alarm table and the refusal to change it.

#include "api/alarms_endpoints.hpp"

#include <string>

#include "api/endpoint_answers.hpp"
#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/local_minute.hpp"

namespace api {

namespace {

/// The table of a release without alarms, at the time known.
// uses-cert: stamp GOLD 7A71-0168-F036-DEF5
std::string emptyTable(const std::expected<svc::UtcTime, svc::ClockError>& utc)
{
    JsonBuilder body;
    body.addBool(keys::kTimeValid, JsonBool{utc.has_value()});
    body.addText(keys::kLocalTime,
                 utc ? writeLocalMinute(romeMinuteOf(*utc)) : std::string());
    body.addArray(keys::kAlarms, JsonArrayBuilder{});
    return body.str();
}

}  // namespace

// uses-cert: stamp GOLD 917B-DB51-CDC0-15BB
boot::HttpResponse AlarmsPlaceholderEndpoint::handle(
    const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Get, commands::CommandId::TimerRead};
    if (const auto refusal = refusalOf(request, route, gate_)) {
        return *refusal;
    }
    return okResponse(emptyTable(clock_.utc(time_.now())));
}

// uses-cert: stamp GOLD D9B6-C1B1-3DF0-9DFB
boot::HttpResponse AlarmsRefusalEndpoint::handle(
    const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Put, commands::CommandId::TimerWrite};
    if (const auto refusal = refusalOf(request, route, gate_)) {
        return *refusal;
    }
    return portFailureResponse(PortDomain::Alarms, PortFailure::NotAvailable);
}

}  // namespace api
