// uses-cert: stamp-file GOLD A441-3305-FBE7-BC9A
/// @file
/// The HTTP seam as seen by a start that may be tried again.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string_view>

#include "boot/http_types.hpp"
#include "boot_shell/esp_http_api.hpp"
#include "boot_shell/esp_http_handler.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Forwards to the HTTP seam only what an earlier attempt has not done: a
/// listening server is not started again, and the server refuses a route it
/// already has. Each attempt must make the same calls in the same order.
// uses-cert: stamp GOLD 0A32-B04C-0D4D-60B7
class ResumingHttpApi final : public IEspHttpApi {
public:
    /// Forwards to the seam, which must outlive this object.
    explicit ResumingHttpApi(IEspHttpApi& http) noexcept;

    /// Begins an attempt: the next route is the first one again.
    void rewind() noexcept;

    /// Starts the server, unless it already listens.
    [[nodiscard]] std::expected<void, EspCode> start(
        std::uint16_t port) override;

    /// Registers the route, unless the server already took it.
    [[nodiscard]] std::expected<void, EspCode> registerRoute(
        std::string_view path, boot::HttpMethod method,
        IEspHttpHandler& handler) override;

    /// Forwards the loopback probe.
    [[nodiscard]] EspResult<std::uint16_t> requestStatus(
        std::uint16_t port, std::string_view path) const override;

private:
    IEspHttpApi& http_;
    bool listening_ = false;
    /// Routes the server has taken.
    std::size_t registered_ = 0;
    /// Routes asked for in the current attempt.
    std::size_t asked_ = 0;
};

}  // namespace boot_shell
