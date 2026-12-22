// uses-cert: stamp-file GOLD 5B2D-7EDB-6228-B9B6
/// @file
/// JSON of the Bluetooth routes, as the legacy firmware wrote it.
#pragma once

#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "api/api_error.hpp"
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

/// The speaker of {"mac":…,"name":…}; the name may be left out. An address
/// is twelve hexadecimal digits.
[[nodiscard]] std::expected<BtSpeaker, ApiError> parseBtSpeaker(
    std::string_view body);

/// The attempts of {"times":0..15}.
[[nodiscard]] std::expected<ReconnectAttempts, ApiError> parseAutoReconnect(
    std::string_view body);

/// The mask of {"codec_mask":0..63}.
[[nodiscard]] std::expected<A2dpCodecMask, ApiError> parseCodecMask(
    std::string_view body);

}  // namespace api
