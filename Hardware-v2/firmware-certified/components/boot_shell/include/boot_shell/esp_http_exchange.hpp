// uses-cert: stamp-file GOLD 61FD-E44C-903A-3285
/// @file
/// One HTTP request and its answer, as the ESP-IDF server hands it over.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "boot/http_types.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// The request being served. Reading the body consumes it block by block.
// uses-cert: stamp GOLD B011-3568-5028-8A40
class IEspHttpExchange {
public:
    /// Lets the concrete exchange release its resources.
    virtual ~IEspHttpExchange() = default;

    /// Declared length of the request body, from its header.
    [[nodiscard]] virtual std::size_t contentLength() const = 0;

    /// Reads the next bytes of the body into the buffer. A command: the count
    /// of bytes it read is then given by bytesRead().
    [[nodiscard]] virtual EspResult<void> readBody(
        std::span<std::uint8_t> buffer) = 0;

    /// Bytes read by the last readBody(); zero means the body has ended.
    [[nodiscard]] virtual std::size_t bytesRead() const = 0;

    /// Sends the answer: a status and a text body.
    [[nodiscard]] virtual EspResult<void> reply(boot::HttpStatus status,
                                                std::string_view body) = 0;
};

}  // namespace boot_shell
