// uses-cert: stamp-file GOLD 5853-CD71-B135-676B
/// @file
/// Sends the answer of a boot endpoint through an HTTP exchange.
#pragma once

#include <cstddef>
#include <span>

#include "boot/http_types.hpp"
#include "boot_shell/esp_http_exchange.hpp"
#include "boot_shell/esp_values.hpp"
#include "core/quantity.hpp"

namespace boot_shell {

/// Sends the status and the text body of the answer. Returns true when the
/// answer was sent, so that the route can tell a served request from one the
/// server dropped.
[[nodiscard]] bool sendAnswer(IEspHttpExchange& exchange,
                              const boot::HttpResponse& response);

/// Sends the body in chunks of at most the given size, then the final chunk.
/// It stops at the first failure and sends nothing more, so that a cut body
/// is never closed as a whole one. The size must not be zero.
[[nodiscard]] EspResult<void> sendChunked(
    IEspHttpExchange& exchange, std::span<const std::byte> body,
    core::Size<core::bytes> chunkSize);

}  // namespace boot_shell
