// uses-cert: stamp-file GOLD 7E30-723F-A036-DA22
/// @file
/// ESP-IDF implementation of one HTTP exchange. Compiled for the target only.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "boot_shell/content_constants.hpp"
#include "boot_shell/esp_http_exchange.hpp"

struct httpd_req;

namespace boot_shell {

/// Wraps the request that the ESP-IDF server hands to a handler.
// uses-cert: stamp GOLD 53CB-2940-FFF7-48D5
class IdfHttpExchange final : public IEspHttpExchange {
public:
    /// Wraps the request, which the server keeps alive while it is served.
    explicit IdfHttpExchange(httpd_req* handed) noexcept;

    /// The wrapped request, for the calls that hold it open. Fixed for the
    /// life of the exchange, so it needs no accessor.
    httpd_req* const request;


    /// The query of the URI, as the server kept it.
    [[nodiscard]] std::string queryText() const override;

    /// Declared length of the request body.
    [[nodiscard]] std::size_t contentLength() const override;

    /// Receives the next bytes of the body into the buffer.
    [[nodiscard]] EspResult<void> readBody(
        std::span<std::uint8_t> buffer) override;

    /// Bytes the last read received.
    [[nodiscard]] std::size_t bytesRead() const override;

    /// Sends the status line and the body of the answer.
    [[nodiscard]] EspResult<void> reply(boot::HttpStatus status,
                                        std::string_view body) override;

    /// Sets the MIME type of the answer.
    [[nodiscard]] EspResult<void> setContentType(ContentType type) override;

    /// True when the request has the header with this value.
    [[nodiscard]] bool headerIs(const char* name,
                                std::string_view value) const override;

    /// Copies the value and adds it as the ETag header.
    [[nodiscard]] EspResult<void> setEntityTag(
        std::string_view value) override;

    /// Adds the header to the answer.
    [[nodiscard]] EspResult<void> setHeader(HeaderField field) override;

    /// Sends one block of a chunked body.
    [[nodiscard]] EspResult<void> sendChunk(
        std::span<const std::byte> chunk) override;

    /// Sends the final empty chunk.
    [[nodiscard]] EspResult<void> endChunks() override;

private:
    /// Count of the last read, kept apart so the read stays one command.
    // uses-cert: stamp GOLD F809-6B2A-8FFE-7090
    struct ReadTally {
        /// Bytes the last read received.
        std::size_t bytes = 0;
    };

    ReadTally tally_;
    /// The ETag value with its end, alive until the answer is sent.
    std::array<char, kEntityTagMaxChars + 1> entityTag_{};
};

}  // namespace boot_shell
