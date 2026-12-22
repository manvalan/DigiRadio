// uses-cert: stamp-file GOLD B4E5-7463-6126-2B8E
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
// uses-cert: stamp GOLD 4655-60A7-DA01-99B6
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

// uses-cert: stamp GOLD 2812-54F1-34A8-5171
boot::HttpResponse AlarmsPlaceholderEndpoint::handle(
    const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Get, commands::CommandId::TimerRead};
    if (const auto refusal = refusalOf(request, route, gate_)) {
        return *refusal;
    }
    return okResponse(emptyTable(clock_.utc(time_.now())));
}

// uses-cert: stamp GOLD 1687-E644-8D2D-D328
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
