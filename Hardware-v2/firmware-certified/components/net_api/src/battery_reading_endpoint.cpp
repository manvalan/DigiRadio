// uses-cert: stamp-file GOLD 2079-3994-8A65-206A
/// @file
/// The battery reading route: gate, copy of the status, answer.

#include "api/battery_reading_endpoint.hpp"

#include "api/battery_reading_codec.hpp"
#include "api/endpoint_answers.hpp"

namespace api {

// uses-cert: stamp GOLD AB1C-21EC-5851-B069
boot::HttpResponse BatteryReadingEndpoint::handle(
    const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Get, commands::CommandId::SystemRead};
    if (const auto refusal = refusalOf(request, route, ports_.gate)) {
        return *refusal;
    }
    // One copy of the cell, so the status and the decision are one round.
    const auto report = ports_.status.report();
    return okResponse(serializeBattery(
        {.fitted = ports_.fitment.fitted(),
         .status = report ? report->status : power::PowerStatus{},
         .charge = report ? std::optional{report->charge} : std::nullopt}));
}

}  // namespace api
