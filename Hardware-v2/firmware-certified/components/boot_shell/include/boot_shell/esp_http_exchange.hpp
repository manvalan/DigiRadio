// uses-cert: stamp-file GOLD EA09-C272-EF8B-6898
/// @file
/// One HTTP request and its answer, as the ESP-IDF server hands it over.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

#include "boot/http_types.hpp"
#include "boot_shell/content_type.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// The request being served. Reading the body consumes it block by block.
// uses-cert: stamp GOLD 20EC-E0D8-3BAC-4698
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

    /// The query of the address, without the question mark; empty when
    /// there is none.
    // uses-cert: stamp GOLD A84E-B611-DD58-F5BD
    [[nodiscard]] virtual std::string queryText() const { return {}; }

    /// Sends the answer: a status and a text body.
    [[nodiscard]] virtual EspResult<void> reply(boot::HttpStatus status,
                                                std::string_view body) = 0;

    /// Declares what the body holds. Effective only before the answer
    /// starts; the status of a chunked answer is 200.
    [[nodiscard]] virtual EspResult<void> setContentType(
        ContentType type) = 0;

    /// Adds a header to the answer, before the answer starts.
    [[nodiscard]] virtual EspResult<void> setHeader(HeaderField field) = 0;

    /// Sends the next block of a chunked body. An empty block sends nothing,
    /// because on the wire it would end the answer.
    [[nodiscard]] virtual EspResult<void> sendChunk(
        std::span<const std::byte> chunk) = 0;

    /// Ends a chunked body with its final empty chunk.
    [[nodiscard]] virtual EspResult<void> endChunks() = 0;
};

}  // namespace boot_shell
