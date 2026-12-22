// uses-cert: stamp-file GOLD 335F-606F-F814-DD5F
/// @file
/// The battery route: gate, one command through the dispatcher, answer.

#include "api/battery_endpoint.hpp"

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/platform_answers.hpp"
#include "api/status_answers.hpp"

namespace api {

// uses-cert: stamp GOLD 12E2-7B2A-6C02-9D39
boot::HttpResponse BatteryFittedEndpoint::handle(
    const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Post,
                      commands::CommandId::BatteryFittedSet};
    if (const auto refusal = refusalOf(request, route, ports_.gate)) {
        return *refusal;
    }
    const auto done = ports_.dispatcher.handleBatteryFitted(
        route.command, commands::Channel::Http, ports_.fitment, wanted_);
    if (!done) {
        return platformFailureResponse(done.error());
    }
    const bool fitted =
        ports_.fitment.fitted() == power::BatteryFitted::Yes;
    return okResponse(statusAnswer(fitted ? tokens::kYes : tokens::kNo));
}

}  // namespace api
