// uses-cert: stamp-file GOLD DFDC-8BDF-ABC3-8A13
/// @file
/// ESP-IDF implementation of one HTTP exchange. Compiled for the target only.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

#include "boot_shell/esp_http_exchange.hpp"

struct httpd_req;

namespace boot_shell {

/// Wraps the request that the ESP-IDF server hands to a handler.
// uses-cert: stamp GOLD 2A16-755F-F586-9C4D
class IdfHttpExchange final : public IEspHttpExchange {
public:
    /// Wraps the request, which the server keeps alive while it is served.
    explicit IdfHttpExchange(httpd_req* request) noexcept;

    /// The wrapped request, for the calls that hold it open.
    [[nodiscard]] httpd_req* request() const noexcept;

    /// Declared length of the request body.
    [[nodiscard]] std::size_t contentLength() const override;

    /// Receives the next bytes of the body into the buffer.
    [[nodiscard]] EspResult<void> readBody(
        std::span<std::uint8_t> buffer) override;

    /// Bytes the last read received.
    [[nodiscard]] std::size_t bytesRead() const override;

    /// The query of the address; empty when absent or too long.
    [[nodiscard]] std::string queryText() const override;

    /// Sends the status line and the body of the answer.
    [[nodiscard]] EspResult<void> reply(boot::HttpStatus status,
                                        std::string_view body) override;

    /// Sets the MIME type of the answer.
    [[nodiscard]] EspResult<void> setContentType(ContentType type) override;

    /// Adds the header to the answer.
    [[nodiscard]] EspResult<void> setHeader(HeaderField field) override;

    /// Sends one block of a chunked body.
    [[nodiscard]] EspResult<void> sendChunk(
        std::span<const std::byte> chunk) override;

    /// Sends the final empty chunk.
    [[nodiscard]] EspResult<void> endChunks() override;

private:
    /// Count of the last read, kept apart so the read stays one command.
    // uses-cert: stamp GOLD 47CF-3E76-2782-FB84
    struct ReadTally {
        /// Bytes the last read received.
        std::size_t bytes = 0;
    };

    httpd_req* request_;
    ReadTally tally_;
};

}  // namespace boot_shell
