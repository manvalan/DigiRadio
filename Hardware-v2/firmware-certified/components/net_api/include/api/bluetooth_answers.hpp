// uses-cert: stamp-file GOLD 76AE-59AB-7B92-6E00
/// @file
/// The answer of a Bluetooth operation that failed.
#pragma once

#include "api/port_failure.hpp"
#include "boot/http_types.hpp"

namespace api {

/// 500 with the token of the legacy firmware for a module that is off
/// (not_booted), silent (at_timeout) or refusing (at_error); every other
/// failure has its row of the audio family.
[[nodiscard]] boot::HttpResponse bluetoothFailureResponse(
    PortFailure failure);

}  // namespace api
