// uses-cert: stamp-file GOLD ED1B-CCCC-6B22-C1C9
/// @file
/// The battery reading route: gate, copy of the status, answer.

#include "api/battery_reading_endpoint.hpp"

#include "api/battery_reading_codec.hpp"
#include "api/endpoint_answers.hpp"

namespace api {

// uses-cert: stamp GOLD D528-15A0-DBA3-3C8B
boot::HttpResponse BatteryReadingEndpoint::handle(
    const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Get, commands::CommandId::SystemRead};
    if (const auto refusal = refusalOf(request, route, ports_.gate)) {
        return *refusal;
    }
    return okResponse(serializeBattery(
        {ports_.fitment.fitted(), ports_.status.latest()}));
}

}  // namespace api
