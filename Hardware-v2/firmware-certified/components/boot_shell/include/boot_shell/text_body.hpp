// uses-cert: stamp-file GOLD D5E7-CE0C-A8D8-618E
/// @file
/// The whole text body of a request, read within a limit.
#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <string>

#include "boot/http_types.hpp"
#include "boot_shell/esp_http_exchange.hpp"
#include "core/quantity.hpp"

namespace boot_shell {

/// Reads the body block by block through the given storage. A body longer
/// than the limit, or one that can not be read, gives the answer that
/// refuses it instead.
[[nodiscard]] std::expected<std::string, boot::HttpResponse> readTextBody(
    IEspHttpExchange& exchange, std::span<std::uint8_t> block,
    core::Size<core::bytes> limit);

}  // namespace boot_shell
