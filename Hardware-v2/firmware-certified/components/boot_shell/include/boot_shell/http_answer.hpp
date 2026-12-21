// uses-cert: stamp-file GOLD A6DB-A610-C688-5485
/// @file
/// Sends the answer of a boot endpoint through an HTTP exchange.
#pragma once

#include "boot/http_types.hpp"
#include "boot_shell/esp_http_exchange.hpp"

namespace boot_shell {

/// Sends the status and the text body of the answer. Returns true when the
/// answer was sent, so that the route can tell a served request from one the
/// server dropped.
[[nodiscard]] bool sendAnswer(IEspHttpExchange& exchange,
                              const boot::HttpResponse& response);

}  // namespace boot_shell
