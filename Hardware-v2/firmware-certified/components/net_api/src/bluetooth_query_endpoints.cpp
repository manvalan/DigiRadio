// uses-cert: stamp-file GOLD B0AF-3D3F-6F0C-F71B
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

// uses-cert: stamp GOLD 548E-C397-F57A-D177
boot::HttpResponse BluetoothStatusEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kQueryRoute, gate_)) {
        return *refusal;
    }
    return bluetoothViewResponse(state_.status(), serializeBtStatus);
}

// uses-cert: stamp GOLD D8CC-2CAE-3834-EF91
boot::HttpResponse PairedDevicesEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kQueryRoute, gate_)) {
        return *refusal;
    }
    return bluetoothViewResponse(state_.paired(), serializeBtDevices);
}


}  // namespace api
