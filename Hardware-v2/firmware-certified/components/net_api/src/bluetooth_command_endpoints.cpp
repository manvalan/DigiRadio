// uses-cert: stamp-file GOLD E550-5AB7-6273-47FF
/// @file
/// The Bluetooth commands: gate, body, one call of the port, answer.
#include "api/bluetooth_command_endpoints.hpp"

#include "api/bluetooth_answers.hpp"
#include "api/bluetooth_codec.hpp"
#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"

namespace api {

namespace {

/// What every command serves.
constexpr Route kCommandRoute{boot::HttpMethod::Post,
                              commands::CommandId::BluetoothControl};

}  // namespace

// uses-cert: stamp GOLD 9DBA-1FFC-F023-BE9C
boot::HttpResponse BtActionEndpoint::handle(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kCommandRoute, gate_)) {
        return *refusal;
    }
    return run();
}

// uses-cert: stamp GOLD 75D2-B133-B734-10A7
boot::HttpResponse BtActionEndpoint::run()
{
    if (action_ == BtAction::Pair) {
        return bluetoothChangeResponse(port_.pairing(PairingRequest::Start),
                                       tokens::kPairingOpen);
    }
    if (action_ == BtAction::StopPairing) {
        return bluetoothChangeResponse(port_.pairing(PairingRequest::Stop),
                                       tokens::kIdle);
    }
    return bluetoothChangeResponse(port_.disconnect(),
                                   tokens::kDisconnected);
}

// uses-cert: stamp GOLD 6750-023B-8600-64ED
boot::HttpResponse AutoReconnectEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kCommandRoute, gate_)) {
        return *refusal;
    }
    const auto times = parseAutoReconnect(request.body);
    if (!times) {
        return bluetoothBodyResponse(times.error());
    }
    return bluetoothChangeResponse(port_.autoReconnect(*times),
                                   tokens::kSaved);
}

}  // namespace api
