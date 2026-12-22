// uses-cert: stamp-file GOLD A1A5-744C-3A48-FCAC
/// @file
/// The Bluetooth queries: gate, one cached read, answer.
#include "api/bluetooth_query_endpoints.hpp"

#include <expected>

#include "api/bluetooth_answers.hpp"
#include "api/bluetooth_codec.hpp"
#include "api/endpoint_answers.hpp"

namespace api {

namespace {

/// What every query serves.
constexpr Route kQueryRoute{boot::HttpMethod::Get,
                            commands::CommandId::BluetoothRead};

/// The value of a port written by its serializer, or the failure.
template <typename View, typename Serializer>
// uses-cert: stamp GOLD 1F31-59FA-B361-8BE1
boot::HttpResponse viewAnswer(const std::expected<View, PortFailure>& view,
                              Serializer serialize)
{
    if (!view) {
        return bluetoothFailureResponse(view.error());
    }
    return okResponse(serialize(*view));
}

}  // namespace

// uses-cert: stamp GOLD 768E-2AD4-FD87-D172
boot::HttpResponse BluetoothStatusEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kQueryRoute, gate_)) {
        return *refusal;
    }
    return viewAnswer(state_.status(), serializeBtStatus);
}

// uses-cert: stamp GOLD D59D-F69B-46B3-018E
boot::HttpResponse PairedDevicesEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kQueryRoute, gate_)) {
        return *refusal;
    }
    return viewAnswer(state_.paired(), serializeBtDevices);
}

// uses-cert: stamp GOLD 3540-78BF-4AEC-7D23
boot::HttpResponse A2dpCodecEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kQueryRoute, gate_)) {
        return *refusal;
    }
    return viewAnswer(state_.codec(), serializeA2dpCodec);
}

// uses-cert: stamp GOLD 877C-F2E0-7A5A-085D
boot::HttpResponse SavedSpeakerEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kQueryRoute, gate_)) {
        return *refusal;
    }
    return viewAnswer(store_.saved(), serializeBtSpeaker);
}

}  // namespace api
