// uses-cert: stamp-file GOLD AF3B-4077-9569-FD6F
/// @file
/// The bridge routes: gate, token, body, one call of the service, answer.
#include "api/dsp_bridge_endpoint.hpp"

#include <array>
#include <cstddef>
#include <expected>
#include <string_view>

#include "api/api_error.hpp"
#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "api/status_answers.hpp"
#include "dsp/net_address.hpp"

namespace api {
namespace {

using boot::HttpStatus;

/// Status and reason of one refusal of the bridge.
// uses-cert: stamp GOLD F004-3731-160F-678C
struct Refusal {
    HttpStatus status;
    std::string_view reason;
};

/// The refusals, in the order of dsp::BridgeError.
constexpr auto kRefusals = std::to_array<Refusal>({
    {HttpStatus::ServiceUnavailable, tokens::kAnalogOff},
    {HttpStatus::Conflict, tokens::kOtaInProgress},
    {HttpStatus::ServiceUnavailable, tokens::kNoMemory},
    {HttpStatus::Conflict, tokens::kBusy},
    {HttpStatus::Conflict, tokens::kAlreadyOpen},
    {HttpStatus::Conflict, tokens::kBusy},
    {HttpStatus::Conflict, tokens::kBusy},
    {HttpStatus::Conflict, tokens::kBusy},
});

static_assert(kRefusals.size() ==
                  static_cast<std::size_t>(dsp::BridgeError::Busy) + 1,
              "every bridge refusal needs its row");

/// The host address of a text.
// uses-cert: stamp GOLD FD6C-EC6C-26E7-DCBB
std::expected<dsp::Ipv4Address, ApiError> addressOf(const std::string& text)
{
    const auto address = dsp::parseIpv4(text);
    if (!address) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return *address;
}

/// The peer of {"peer":…}.
// uses-cert: stamp GOLD 7457-1243-1DBE-806F
std::expected<dsp::Ipv4Address, ApiError> peerOf(std::string_view body)
{
    return JsonReader::parse(body)
        .and_then([](const JsonObject& object) {
            return object.text(keys::kPeer);
        })
        .and_then(addressOf);
}

/// The answer to a refused opening.
// uses-cert: stamp GOLD F56C-C67C-FE7E-8A9C
boot::HttpResponse refused(dsp::BridgeError error)
{
    const Refusal& row = kRefusals[static_cast<std::size_t>(error)];
    return {row.status, errorAnswer(row.reason)};
}

}  // namespace

// uses-cert: stamp GOLD 4187-F053-88B0-04B3
boot::HttpResponse DspBridgeEndpoint::handle(const boot::HttpRequest& request)
{
    const auto id = wanted_ == BridgeSwitch::On
                        ? commands::CommandId::BridgeOpen
                        : commands::CommandId::BridgeClose;
    const Route route{boot::HttpMethod::Post, id};
    if (const auto refusal = refusalOf(request, route, ports_.gate)) {
        return *refusal;
    }
    const auto command =
        ports_.dispatcher.token(id, commands::Channel::Http);
    if (!command) {
        return forbiddenResponse();
    }
    if (wanted_ == BridgeSwitch::On) {
        return open(*command, request);
    }
    return close(*command);
}

// uses-cert: stamp GOLD 570C-F1CD-B0F9-A030
boot::HttpResponse DspBridgeEndpoint::open(
    const platform::ExplicitCommand& command,
    const boot::HttpRequest& request)
{
    const auto peer = peerOf(request.body);
    if (!peer) {
        return requestErrorResponse(BodyRule::ByMember, peer.error());
    }
    const auto done = ports_.bridge.open(
        command, {*peer, dsp::BridgeScope::Parameters});
    if (!done) {
        return refused(done.error());
    }
    return okResponse(statusAnswer(tokens::kOn));
}

// uses-cert: stamp GOLD 699F-4DB7-53E6-72B4
boot::HttpResponse DspBridgeEndpoint::close(
    const platform::ExplicitCommand& command)
{
    ports_.bridge.close(command);
    return okResponse(statusAnswer(tokens::kOff));
}

}  // namespace api
