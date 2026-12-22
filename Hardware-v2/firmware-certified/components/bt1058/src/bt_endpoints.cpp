// uses-cert: stamp-file GOLD 9328-1ED2-A813-7F54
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

// uses-cert: stamp GOLD 3006-0E3F-6058-EB50
BtPairEndpoint::BtPairEndpoint(BtPairRequestCell& request) noexcept
    : request_(request)
{
}

// uses-cert: stamp GOLD 3DDC-CEEF-CEBE-BB89
boot::HttpResponse BtPairEndpoint::handle(const boot::HttpRequest& request)
{
    if (request.method != boot::HttpMethod::Post) {
        return boot::notServedResponse();
    }
    request_.requestOpen();
    boot::JsonObjectBuilder json;
    json.addText(kJsonPairingField, kJsonPairingRequested);
    return boot::HttpResponse{boot::HttpStatus::Accepted, json.str()};
}

}  // namespace bt1058
