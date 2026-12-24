// uses-cert: stamp-file GOLD 6984-77E9-B71A-10B1
/// @file
/// JSON of the Bluetooth routes, as the legacy firmware wrote it.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "api/api_error.hpp"
#include "api/bluetooth_views.hpp"

namespace api {

/// {"booted","pairing","a2dp","device_name","auto_reconnect","job"}.
[[nodiscard]] std::string serializeBtStatus(const BtStatusView& view);

/// {"devices":[{"index","mac","name"}]}.
[[nodiscard]] std::string serializeBtDevices(
    const std::vector<BtDeviceView>& devices);

/// {"devices":[{"index","mac","name","rssi_dbm"}]}.
[[nodiscard]] std::string serializeBtScan(
    const std::vector<BtScanHit>& hits);

/// {"configured":false}, or {"configured":true,"mac","name"}.
[[nodiscard]] std::string serializeBtSpeaker(
    const std::optional<BtSpeaker>& speaker);

/// {"status":"ok","unpaired":bool} of a forgotten speaker.
[[nodiscard]] std::string serializeBtForgotten(BtUnpairing unpairing);

/// {"codec":word}.
[[nodiscard]] std::string serializeA2dpCodec(A2dpCodec codec);

/// The speaker of {"mac":…,"name":…}; the name may be left out. An address
/// is twelve hexadecimal digits.
[[nodiscard]] std::expected<BtSpeaker, ApiError> parseBtSpeaker(
    std::string_view body);

/// The seconds of {"seconds":1..255}; the default for an empty body, for no
/// member or for a number out of range, as the legacy firmware.
[[nodiscard]] std::expected<BtScanDuration, ApiError> parseBtScan(
    std::string_view body);

/// Why a connection body is refused.
enum class BtConnectError : std::uint8_t {
    /// No readable twelve digit address.
    InvalidMac,
    /// A name or a save flag of another type or not acceptable.
    InvalidMember
};

/// The speaker of {"mac":…,"name":…,"save":…}; the last two may be left out.
[[nodiscard]] std::expected<BtConnectRequest, BtConnectError> parseBtConnect(
    std::string_view body);

/// The attempts of {"times":0..15}.
[[nodiscard]] std::expected<ReconnectAttempts, ApiError> parseAutoReconnect(
    std::string_view body);

/// The mask of {"codec_mask":0..63}.
[[nodiscard]] std::expected<A2dpCodecMask, ApiError> parseCodecMask(
    std::string_view body);

}  // namespace api
