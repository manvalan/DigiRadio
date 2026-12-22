// uses-cert: stamp-file GOLD AB53-DC09-1507-C3A6
/// @file
/// The answer of a Bluetooth operation that failed.
#pragma once

#include <expected>
#include <string_view>

#include "api/api_error.hpp"
#include "api/endpoint_answers.hpp"
#include "api/port_failure.hpp"
#include "boot/http_types.hpp"

namespace api {

/// 500 with the token of the legacy firmware for a module that is off
/// (not_booted), silent (at_timeout) or refusing (at_error); every other
/// failure has its row of the audio family.
[[nodiscard]] boot::HttpResponse bluetoothFailureResponse(
    PortFailure failure);

/// 400 with the token of the legacy Bluetooth parsers: missing_field for an
/// absent member, invalid_json for anything else.
[[nodiscard]] boot::HttpResponse bluetoothBodyResponse(ApiError error);

/// {"status":status} of a change that was made, or the failure.
[[nodiscard]] boot::HttpResponse bluetoothChangeResponse(
    const std::expected<void, PortFailure>& done, std::string_view status);

/// The value of a port written by its serializer, or the failure.
template <typename View, typename Serializer>
// uses-cert: stamp GOLD 277D-5E69-F46A-E519
[[nodiscard]] boot::HttpResponse bluetoothViewResponse(
    const std::expected<View, PortFailure>& view, Serializer serialize)
{
    if (!view) {
        return bluetoothFailureResponse(view.error());
    }
    return okResponse(serialize(*view));
}

}  // namespace api
