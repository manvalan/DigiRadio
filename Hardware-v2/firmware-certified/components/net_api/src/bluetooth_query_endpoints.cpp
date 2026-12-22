// uses-cert: stamp-file GOLD 3585-AFBB-B606-2356
/// @file
/// The Bluetooth queries: gate, one cached read, answer.
#include "api/bluetooth_query_endpoints.hpp"

#include "api/bluetooth_answers.hpp"
#include "api/bluetooth_codec.hpp"
#include "api/endpoint_answers.hpp"

namespace api {

namespace {

/// What every query serves.
constexpr Route kQueryRoute{boot::HttpMethod::Get,
                            commands::CommandId::BluetoothRead};

}  // namespace

// uses-cert: stamp GOLD C535-7347-C5D2-CBC4
boot::HttpResponse BluetoothStatusEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kQueryRoute, gate_)) {
        return *refusal;
    }
    return bluetoothViewResponse(state_.status(), serializeBtStatus);
}

// uses-cert: stamp GOLD 0C87-5666-B1BA-2926
boot::HttpResponse PairedDevicesEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kQueryRoute, gate_)) {
        return *refusal;
    }
    return bluetoothViewResponse(state_.paired(), serializeBtDevices);
}


}  // namespace api
