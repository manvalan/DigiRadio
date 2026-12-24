// uses-cert: stamp-file GOLD 40FD-FE2B-EF9B-3EA0
/// @file
/// The codec and the saved speaker: gate, body, one call of a port, answer.
#include "api/bluetooth_setting_endpoints.hpp"

#include "api/bluetooth_answers.hpp"
#include "api/bluetooth_codec.hpp"
#include "api/json_keys.hpp"

namespace api {

namespace {

/// What the queries serve.
constexpr Route kShowRoute{boot::HttpMethod::Get,
                           commands::CommandId::BluetoothRead};

/// What the writes serve.
constexpr Route kKeepRoute{boot::HttpMethod::Post,
                           commands::CommandId::BluetoothControl};

/// What the erase serves.
constexpr Route kForgetRoute{boot::HttpMethod::Delete,
                             commands::CommandId::BluetoothControl};

}  // namespace

// uses-cert: stamp GOLD F8AC-CBCF-4FFB-3958
boot::HttpResponse A2dpCodecEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Post) {
        return admit(request);
    }
    return show(request);
}

// uses-cert: stamp GOLD 1327-9DF8-66FA-634F
boot::HttpResponse A2dpCodecEndpoint::show(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kShowRoute, gate_)) {
        return *refusal;
    }
    return bluetoothViewResponse(state_.codec(), serializeA2dpCodec);
}

// uses-cert: stamp GOLD ED92-5AAF-D442-9E25
boot::HttpResponse A2dpCodecEndpoint::admit(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kKeepRoute, gate_)) {
        return *refusal;
    }
    const auto mask = parseCodecMask(request.body);
    if (!mask) {
        return bluetoothBodyResponse(mask.error());
    }
    return bluetoothChangeResponse(port_.codecs(*mask), tokens::kSaved);
}

// uses-cert: stamp GOLD 4A53-0B52-60F0-DD15
boot::HttpResponse SavedSpeakerEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Post) {
        return keep(request);
    }
    if (request.method == boot::HttpMethod::Delete) {
        return forget(request);
    }
    return show(request);
}

// uses-cert: stamp GOLD 252D-8E23-92BA-23BE
boot::HttpResponse SavedSpeakerEndpoint::show(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kShowRoute, gate_)) {
        return *refusal;
    }
    return bluetoothViewResponse(store_.saved(), serializeBtSpeaker);
}

// uses-cert: stamp GOLD 7F96-73C7-618C-B4A4
boot::HttpResponse SavedSpeakerEndpoint::keep(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kKeepRoute, gate_)) {
        return *refusal;
    }
    const auto speaker = parseBtSpeaker(request.body);
    if (!speaker) {
        return bluetoothBodyResponse(speaker.error());
    }
    return bluetoothChangeResponse(store_.save(*speaker), tokens::kSaved);
}

// uses-cert: stamp GOLD 72ED-757E-E23D-AD11
boot::HttpResponse SavedSpeakerEndpoint::forget(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kForgetRoute, gate_)) {
        return *refusal;
    }
    return bluetoothViewResponse(store_.clear(), serializeBtForgotten);
}

}  // namespace api
