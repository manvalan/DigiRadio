// uses-cert: stamp-file GOLD 7CD1-1FBA-A5F1-551F
/// @file
/// The battery reading route: gate, copy of the status, answer.

#include "api/battery_reading_endpoint.hpp"

#include "api/battery_reading_codec.hpp"
#include "api/endpoint_answers.hpp"

namespace api {

// uses-cert: stamp GOLD 8D25-F4E6-A492-FCC5
boot::HttpResponse BatteryReadingEndpoint::handle(
    const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Get, commands::CommandId::SystemRead};
    if (const auto refusal = refusalOf(request, route, ports_.gate)) {
        return *refusal;
    }
    const auto report = ports_.status.report();
    return okResponse(serializeBattery(
        {.fitted = ports_.fitment.fitted(),
         .status = ports_.status.latest(),
         .charge = report ? std::optional{report->charge} : std::nullopt}));
}

}  // namespace api
