// uses-cert: stamp-file GOLD 9A74-228B-9E13-EB43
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
// uses-cert: stamp GOLD 4A3E-BB1A-07D4-08D9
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
// uses-cert: stamp GOLD 5665-ECA6-B65D-AFB6
std::expected<dsp::Ipv4Address, ApiError> addressOf(const std::string& text)
{
    const auto address = dsp::parseIpv4(text);
    if (!address) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return *address;
}

/// The peer of {"peer":…}.
// uses-cert: stamp GOLD 877C-C754-77A1-286A
std::expected<dsp::Ipv4Address, ApiError> peerOf(std::string_view body)
{
    return JsonReader::parse(body)
        .and_then([](const JsonObject& object) {
            return object.text(keys::kPeer);
        })
        .and_then(addressOf);
}

/// The answer to a refused opening.
// uses-cert: stamp GOLD 2C64-F7A6-8B09-2309
boot::HttpResponse refused(dsp::BridgeError error)
{
    const Refusal& row = kRefusals[static_cast<std::size_t>(error)];
    return {row.status, errorAnswer(row.reason)};
}

}  // namespace

// uses-cert: stamp GOLD 8921-B8F8-9E9E-2B63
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

// uses-cert: stamp GOLD 8387-9CB1-4C32-9E61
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

// uses-cert: stamp GOLD AECE-99C0-2088-E39E
boot::HttpResponse DspBridgeEndpoint::close(
    const platform::ExplicitCommand& command)
{
    ports_.bridge.close(command);
    return okResponse(statusAnswer(tokens::kOff));
}

}  // namespace api
