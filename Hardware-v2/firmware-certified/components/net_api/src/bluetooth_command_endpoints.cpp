// uses-cert: stamp-file GOLD 1249-F75D-ADA2-0F4A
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

// uses-cert: stamp GOLD C66B-E9B2-5C18-2B28
boot::HttpResponse BtActionEndpoint::handle(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kCommandRoute, gate_)) {
        return *refusal;
    }
    return run();
}

// uses-cert: stamp GOLD AD6B-7B78-AAAE-0FD6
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
                                   tokens::kOk);
}

// uses-cert: stamp GOLD 5FA8-3B48-EFE8-ECA7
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
