// uses-cert: stamp-file GOLD 5CE1-163A-CD44-64EA
/// @file
/// The start of a listening command: on, coming on or refused.

#include "api/listen_answers.hpp"

#include "api/json_keys.hpp"
#include "api/platform_answers.hpp"
#include "api/status_answers.hpp"

namespace api {

// uses-cert: stamp GOLD F1BA-C570-C553-332C
std::optional<boot::HttpResponse> listenStop(
    const ListenPorts& ports, const std::optional<svc::TuneTarget>& target)
{
    const auto started =
        ports.start.start(target, commands::Channel::Http, ports.clock.now());
    if (!started) {
        return platformFailureResponse(started.error());
    }
    if (*started == ListenStart::Starting) {
        return boot::HttpResponse{boot::HttpStatus::Accepted,
                                  statusAnswer(tokens::kStarting)};
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 73C9-54B1-90C8-5822
void listenedOver(const ListenPorts& ports)
{
    ports.start.listened(commands::Channel::Http);
}

}  // namespace api
