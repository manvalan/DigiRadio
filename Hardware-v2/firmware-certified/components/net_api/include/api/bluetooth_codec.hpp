// uses-cert: stamp-file GOLD DE7B-DD16-0201-C4DA
/// @file
/// JSON of the Bluetooth routes, as the legacy firmware wrote it.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "api/bluetooth_views.hpp"

namespace api {

/// {"booted","pairing","a2dp","device_name","auto_reconnect"}.
[[nodiscard]] std::string serializeBtStatus(const BtStatusView& view);

/// {"devices":[{"index","mac","name"}]}.
[[nodiscard]] std::string serializeBtDevices(
    const std::vector<BtDeviceView>& devices);

/// {"configured":false}, or {"configured":true,"mac","name"}.
[[nodiscard]] std::string serializeBtSpeaker(
    const std::optional<BtSpeaker>& speaker);

/// {"codec":word}.
[[nodiscard]] std::string serializeA2dpCodec(A2dpCodec codec);

}  // namespace api
