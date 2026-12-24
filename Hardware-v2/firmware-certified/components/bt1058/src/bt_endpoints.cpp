// uses-cert: stamp-file GOLD 2F6C-CB44-60D2-4BE9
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
// uses-cert: stamp GOLD 11FE-6D53-D17C-3401
std::string_view a2dpName(bt1058::A2dpState state) noexcept
{
    return bt1058::kA2dpNames[static_cast<std::size_t>(
        std::to_underlying(state))];
}

/// The state of the Bluetooth as one JSON object.
// uses-cert: stamp GOLD A4CB-45B3-291E-BE8B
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
// uses-cert: stamp GOLD 5C77-FCAB-2A40-4FE8
boot::HttpResponse notReadyResponse(boot::BtStatus status)
{
    boot::JsonObjectBuilder json;
    json.addText(boot::kJsonErrorField, bt1058::kErrorBtNotReady);
    json.addText(boot::kJsonStatusField, boot::btStatusName(status));
    return boot::HttpResponse{boot::HttpStatus::Conflict, json.str()};
}

}  // namespace

namespace bt1058 {

// uses-cert: stamp GOLD 5A79-0C7F-3D6C-B8CF
BtStatusEndpoint::BtStatusEndpoint(const BtStatusSources& sources) noexcept
    : sources_(sources)
{
}

// uses-cert: stamp GOLD D030-5010-A551-F893
boot::HttpResponse BtStatusEndpoint::handle(const boot::HttpRequest& request)
{
    if (request.method != boot::HttpMethod::Get) {
        return boot::notServedResponse();
    }
    return boot::HttpResponse{boot::HttpStatus::Ok, statusJson(sources_)};
}

// uses-cert: stamp GOLD 1591-723C-9CE5-57C2
BtPairEndpoint::BtPairEndpoint(const BtRequestPorts& ports) noexcept
    : ports_(ports)
{
}

// uses-cert: stamp GOLD 3C5A-1748-576A-F2A8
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
