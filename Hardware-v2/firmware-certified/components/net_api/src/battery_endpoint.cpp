// uses-cert: stamp-file GOLD 29E0-A301-FBF4-41BB
/// @file
/// The battery route: gate, one command through the dispatcher, answer.

#include "api/battery_endpoint.hpp"

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/platform_answers.hpp"
#include "api/status_answers.hpp"

namespace api {

// uses-cert: stamp GOLD 6F1A-1B15-8D28-9B07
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
