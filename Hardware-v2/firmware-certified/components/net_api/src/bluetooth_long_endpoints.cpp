// uses-cert: stamp-file GOLD 89B4-B84D-C67B-5F13
/// @file
/// The long Bluetooth routes: gate, body, one call of the port, answer.
#include "api/bluetooth_long_endpoints.hpp"

#include <string_view>

#include "api/bluetooth_answers.hpp"
#include "api/bluetooth_codec.hpp"
#include "api/json_keys.hpp"
#include "api/long_constants.hpp"
#include "api/status_answers.hpp"
#include "long_refusal.hpp"

namespace api {

namespace {

/// What every long route serves.
constexpr Route kLongRoute{boot::HttpMethod::Post,
                           commands::CommandId::BluetoothControl};

/// 400 with the reason of a refused connection body.
// uses-cert: stamp GOLD 09EC-5D9F-0CFB-05D1
boot::HttpResponse connectRefusal(BtConnectError error)
{
    const std::string_view reason = error == BtConnectError::InvalidMac
                                        ? tokens::kInvalidMac
                                        : tokens::kInvalidJson;
    return {boot::HttpStatus::BadRequest, errorAnswer(reason)};
}

/// The deadline of a scan of this duration.
// uses-cert: stamp GOLD 773B-30C0-4363-F5AE
core::Delay<core::ms> scanDeadline(BtScanDuration duration)
{
    return core::convertTo<core::ms>(duration.value()) + kBtScanMargin;
}

}  // namespace

// uses-cert: stamp GOLD 672C-24DE-D05E-A5C8
std::optional<boot::HttpResponse> BluetoothPowerEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    return refusalOf(request, kLongRoute, gate_);
}

// uses-cert: stamp GOLD BDC7-E90C-C124-D8B6
boot::HttpResponse BluetoothPowerEndpoint::complete(
    const boot::HttpRequest& /*request*/)
{
    const auto token = target_ == BtPower::On ? tokens::kEnabledModule
                                              : tokens::kDisabledModule;
    return bluetoothChangeResponse(port_.power(target_, kBtPowerDeadline),
                                   token);
}

std::expected<BtScanDuration, boot::HttpResponse>
// uses-cert: stamp GOLD 217E-763B-9A7F-D829
BluetoothScanEndpoint::durationOf(const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kLongRoute, gate_)) {
        return std::unexpected(*refusal);
    }
    const auto duration = parseBtScan(request.body);
    if (!duration) {
        return std::unexpected(bluetoothBodyResponse(duration.error()));
    }
    return *duration;
}

// uses-cert: stamp GOLD DF82-9DB4-15A3-D4A9
std::optional<boot::HttpResponse> BluetoothScanEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    return refusalIn(durationOf(request));
}

// uses-cert: stamp GOLD 6234-4F94-98D6-ACA6
boot::HttpResponse BluetoothScanEndpoint::complete(
    const boot::HttpRequest& request)
{
    const auto duration = durationOf(request);
    if (!duration) {
        return duration.error();
    }
    return bluetoothViewResponse(
        port_.scan(*duration, scanDeadline(*duration)), serializeBtScan);
}

std::expected<BtConnectRequest, boot::HttpResponse>
// uses-cert: stamp GOLD 0829-305B-FC8B-7CE7
BluetoothConnectEndpoint::speakerOf(const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kLongRoute, gate_)) {
        return std::unexpected(*refusal);
    }
    const auto speaker = parseBtConnect(request.body);
    if (!speaker) {
        return std::unexpected(connectRefusal(speaker.error()));
    }
    return *speaker;
}

// uses-cert: stamp GOLD AD3C-6787-241B-4E82
std::optional<boot::HttpResponse> BluetoothConnectEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    return refusalIn(speakerOf(request));
}

// uses-cert: stamp GOLD 4D26-F1F1-86DA-95F6
boot::HttpResponse BluetoothConnectEndpoint::complete(
    const boot::HttpRequest& request)
{
    const auto speaker = speakerOf(request);
    if (!speaker) {
        return speaker.error();
    }
    return bluetoothChangeResponse(
        port_.connect(*speaker, kBtConnectDeadline),
        tokens::kConnectedSpeaker);
}

// uses-cert: stamp GOLD 29C1-06C1-3834-F91F
std::optional<boot::HttpResponse> BluetoothReconnectEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    return refusalOf(request, kLongRoute, gate_);
}

// uses-cert: stamp GOLD 5FCC-4D8F-8757-D131
boot::HttpResponse BluetoothReconnectEndpoint::complete(
    const boot::HttpRequest& /*request*/)
{
    return bluetoothChangeResponse(port_.reconnect(kBtConnectDeadline),
                                   tokens::kConnectedSpeaker);
}

}  // namespace api
