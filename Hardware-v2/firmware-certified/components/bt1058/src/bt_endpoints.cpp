// uses-cert: stamp-file GOLD FD50-8418-5851-DB5B
/// @file
/// Endpoints of bt-status and bt-pair.

#include "bt1058/bt_endpoints.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>

#include "boot/bt_status.hpp"
#include "boot/endpoint_response.hpp"
#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "bt1058/bt_command_constants.hpp"

namespace {

/// Name of an A2DP state in the answer.
// uses-cert: stamp GOLD 5777-2F39-581A-9305
std::string_view a2dpName(bt1058::A2dpState state) noexcept
{
    return bt1058::kA2dpNames[static_cast<std::size_t>(
        std::to_underlying(state))];
}

/// The state of the Bluetooth as one JSON object.
// uses-cert: stamp GOLD 5669-6161-ACE8-36FB
std::string statusJson(const bt1058::BtStatusSources& sources)
{
    boot::JsonObjectBuilder json;
    json.addText(bt1058::kJsonBtStateField,
                 boot::btStatusName(sources.status.get()));
    json.addText(bt1058::kJsonA2dpField, a2dpName(sources.link.a2dp()));
    // Visible: confirmed open, or not yet confirmed closed.
    const auto window = sources.link.pairing();
    const bool open = window == bt1058::BtPairingState::Open ||
                      window == bt1058::BtPairingState::Closing;
    json.addLiteral(bt1058::kJsonPairingField,
                    open ? boot::kJsonTrue : boot::kJsonFalse);
    return json.str();
}

/// The 409 of a command that the module cannot take in this state.
// uses-cert: stamp GOLD B91C-C8B0-F3E4-5FF2
boot::HttpResponse notReadyResponse(boot::BtStatus status)
{
    boot::JsonObjectBuilder json;
    json.addText(boot::kJsonErrorField, bt1058::kErrorBtNotReady);
    json.addText(boot::kJsonStatusField, boot::btStatusName(status));
    return boot::HttpResponse{boot::HttpStatus::Conflict, json.str()};
}

}  // namespace

namespace bt1058 {

// uses-cert: stamp GOLD 2595-125D-59F4-BA76
BtStatusEndpoint::BtStatusEndpoint(const BtStatusSources& sources) noexcept
    : sources_(sources)
{
}

// uses-cert: stamp GOLD F7A6-4C13-F627-68E3
boot::HttpResponse BtStatusEndpoint::handle(const boot::HttpRequest& request)
{
    if (request.method != boot::HttpMethod::Get) {
        return boot::notServedResponse();
    }
    return boot::HttpResponse{boot::HttpStatus::Ok, statusJson(sources_)};
}

// uses-cert: stamp GOLD 30E3-5CB6-C9B1-07DC
BtPairEndpoint::BtPairEndpoint(const BtRequestPorts& ports) noexcept
    : ports_(ports)
{
}

// uses-cert: stamp GOLD 712E-C222-369C-89E3
boot::HttpResponse BtPairEndpoint::handle(const boot::HttpRequest& request)
{
    if (request.method != boot::HttpMethod::Post) {
        return boot::notServedResponse();
    }
    const boot::BtStatus status = ports_.status.get();
    if (status != boot::BtStatus::Ready) {
        return notReadyResponse(status);
    }
    ports_.request.requestOpen();
    boot::JsonObjectBuilder json;
    json.addText(kJsonPairingField, kJsonPairingRequested);
    return boot::HttpResponse{boot::HttpStatus::Accepted, json.str()};
}

}  // namespace bt1058
