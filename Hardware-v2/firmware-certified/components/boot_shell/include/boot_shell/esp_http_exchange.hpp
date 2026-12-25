// uses-cert: stamp-file GOLD 2FF9-045A-20EF-B473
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
// uses-cert: stamp GOLD 2B6C-4343-62A5-E7CC
class IEspHttpExchange {
public:
    /// Lets the concrete exchange release its resources.
    virtual ~IEspHttpExchange() = default;

    /// The query of the request, without the "?"; empty when there is none.
    [[nodiscard]] virtual std::string queryText() const = 0;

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

    /// Declares what the body holds. Effective only before the answer
    /// starts; the status of a chunked answer is 200.
    [[nodiscard]] virtual EspResult<void> setContentType(
        ContentType type) = 0;

    /// True when the request carries the header with exactly this value,
    /// at most kEntityTagMaxChars long. The name has static storage.
    [[nodiscard]] virtual bool headerIs(const char* name,
                                        std::string_view value) const = 0;

    /// Adds the ETag header, before the answer starts. The exchange keeps a
    /// copy of the value, at most kEntityTagMaxChars long.
    [[nodiscard]] virtual EspResult<void> setEntityTag(
        std::string_view value) = 0;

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
