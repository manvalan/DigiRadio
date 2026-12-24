// uses-cert: stamp-file GOLD AC21-21E5-027F-2370
/// @file
/// The battery reading route: gate, copy of the status, answer.

#include "api/battery_reading_endpoint.hpp"

#include "api/battery_reading_codec.hpp"
#include "api/endpoint_answers.hpp"

namespace api {

// uses-cert: stamp GOLD 821A-97CD-5474-B521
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
         .charge = report ? std::optional{report->charge} : std::nullopt,
         .full = report ? report->full : std::nullopt}));
}

}  // namespace api
