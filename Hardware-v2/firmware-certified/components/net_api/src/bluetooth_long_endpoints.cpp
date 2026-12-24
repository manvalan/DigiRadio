// uses-cert: stamp-file GOLD ACAA-C856-33D3-3423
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
// uses-cert: stamp GOLD 9200-89DF-2FC9-3D7C
boot::HttpResponse connectRefusal(BtConnectError error)
{
    const std::string_view reason = error == BtConnectError::InvalidMac
                                        ? tokens::kInvalidMac
                                        : tokens::kInvalidJson;
    return {boot::HttpStatus::BadRequest, errorAnswer(reason)};
}

/// The deadline of a scan of this duration.
// uses-cert: stamp GOLD 8B27-B406-D227-F5A9
core::Delay<core::ms> scanDeadline(BtScanDuration duration)
{
    return core::convertTo<core::ms>(duration.value()) + kBtScanMargin;
}

}  // namespace

// uses-cert: stamp GOLD 257D-1A5B-9511-2F3A
std::optional<boot::HttpResponse> BluetoothPowerEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    return refusalOf(request, kLongRoute, gate_);
}

// uses-cert: stamp GOLD FA5E-0491-7ED5-B965
boot::HttpResponse BluetoothPowerEndpoint::complete(
    const boot::HttpRequest& /*request*/)
{
    const auto token = target_ == BtPower::On ? tokens::kEnabledModule
                                              : tokens::kDisabledModule;
    return bluetoothChangeResponse(port_.power(target_, kBtPowerDeadline),
                                   token);
}

std::expected<BtScanDuration, boot::HttpResponse>
// uses-cert: stamp GOLD E1F3-65D6-29E3-68FF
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

// uses-cert: stamp GOLD 2251-0CC6-8C47-D740
std::optional<boot::HttpResponse> BluetoothScanEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    return refusalIn(durationOf(request));
}

// uses-cert: stamp GOLD 176D-118A-01AC-1510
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
// uses-cert: stamp GOLD BE0A-DBFE-AA22-54D3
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

// uses-cert: stamp GOLD B99D-83B3-F233-E76D
std::optional<boot::HttpResponse> BluetoothConnectEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    return refusalIn(speakerOf(request));
}

// uses-cert: stamp GOLD D3B3-D145-9D90-6DAC
boot::HttpResponse BluetoothConnectEndpoint::complete(
    const boot::HttpRequest& request)
{
    const auto speaker = speakerOf(request);
    if (!speaker) {
        return speaker.error();
    }
    return bluetoothChangeResponse(
        port_.connect(*speaker, kBtConnectDeadline),
        tokens::kOk);
}

// uses-cert: stamp GOLD 7D83-EDA7-5B49-0932
std::optional<boot::HttpResponse> BluetoothReconnectEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    return refusalOf(request, kLongRoute, gate_);
}

// uses-cert: stamp GOLD 1AD8-43E6-3C6C-5714
boot::HttpResponse BluetoothReconnectEndpoint::complete(
    const boot::HttpRequest& /*request*/)
{
    return bluetoothChangeResponse(port_.reconnect(kBtConnectDeadline),
                                   tokens::kOk);
}

}  // namespace api
