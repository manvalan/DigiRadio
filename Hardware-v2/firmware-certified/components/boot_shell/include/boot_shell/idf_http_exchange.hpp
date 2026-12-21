// uses-cert: stamp-file GOLD 5175-369F-CB54-4A7C
/// @file
/// ESP-IDF implementation of one HTTP exchange. Compiled for the target only.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "boot_shell/esp_http_exchange.hpp"

struct httpd_req;

namespace boot_shell {

/// Wraps the request that the ESP-IDF server hands to a handler.
// uses-cert: stamp GOLD A57F-A383-8F0C-6CB2
class IdfHttpExchange final : public IEspHttpExchange {
public:
    /// Wraps the request, which the server keeps alive while it is served.
    explicit IdfHttpExchange(httpd_req* request) noexcept;

    /// Declared length of the request body.
    [[nodiscard]] std::size_t contentLength() const override;

    /// Receives the next bytes of the body into the buffer.
    [[nodiscard]] EspResult<void> readBody(
        std::span<std::uint8_t> buffer) override;

    /// Bytes the last read received.
    [[nodiscard]] std::size_t bytesRead() const override;

    /// Sends the status line and the body of the answer.
    [[nodiscard]] EspResult<void> reply(std::uint16_t statusCode,
                                        std::string_view body) override;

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
