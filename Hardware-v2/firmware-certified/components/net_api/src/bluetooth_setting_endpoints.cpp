// uses-cert: stamp-file GOLD 3DE6-1C50-B261-E279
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

// uses-cert: stamp GOLD 301B-3B51-565E-E6D7
boot::HttpResponse A2dpCodecEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Post) {
        return admit(request);
    }
    return show(request);
}

// uses-cert: stamp GOLD 989A-BA84-96BF-0110
boot::HttpResponse A2dpCodecEndpoint::show(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kShowRoute, gate_)) {
        return *refusal;
    }
    return bluetoothViewResponse(state_.codec(), serializeA2dpCodec);
}

// uses-cert: stamp GOLD EDE4-8079-D610-15F7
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

// uses-cert: stamp GOLD 60E5-E681-338E-E498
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

// uses-cert: stamp GOLD 97AC-5288-2E01-6CBF
boot::HttpResponse SavedSpeakerEndpoint::show(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kShowRoute, gate_)) {
        return *refusal;
    }
    return bluetoothViewResponse(store_.saved(), serializeBtSpeaker);
}

// uses-cert: stamp GOLD 0C9E-20D7-4D75-21E6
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

// uses-cert: stamp GOLD 5176-1707-81FA-7B15
boot::HttpResponse SavedSpeakerEndpoint::forget(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kForgetRoute, gate_)) {
        return *refusal;
    }
    return bluetoothViewResponse(store_.clear(), serializeBtForgotten);
}

}  // namespace api
