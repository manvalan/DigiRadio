// uses-cert: stamp-file GOLD 570A-79B1-F8FE-0F2F
/// @file
/// Route of a boot endpoint: the request, with its text body when it has one,
/// is answered by the endpoint's handle().
#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <string>
#include <string_view>

#include "boot/endpoint.hpp"
#include "boot/http_types.hpp"
#include "boot_shell/shell_constants.hpp"
#include "boot_shell/esp_http_exchange.hpp"
#include "boot_shell/esp_http_handler.hpp"
#include "core/quantity.hpp"

namespace boot_shell {

/// Serves one path and method with an endpoint of the boot core, and keeps
/// track of whether a request has been answered. A body longer than
/// the limit of the route is refused, and so is one that can not be read.
// uses-cert: stamp GOLD 9707-98BE-42AC-37C8
class EndpointRoute final : public IEspHttpHandler {
public:
    /// Serves the endpoint on the path and method, which must outlive the
    /// route. Bodies longer than maxBody are refused.
    EndpointRoute(boot::IEndpoint& endpoint, boot::HttpMethod method,
                  std::string_view path,
                  core::Size<core::bytes> maxBody = kMaxRequestBodyBytes);

    /// Reads the body, answers the request with the endpoint and sends the
    /// answer.
    void onRequest(IEspHttpExchange& exchange) override;

    /// Path the route serves; it lives as long as the route.
    [[nodiscard]] std::string_view path() const noexcept;

    /// True once at least one request has been answered.
    [[nodiscard]] bool served() const noexcept;

private:
    [[nodiscard]] boot::HttpResponse answerFor(IEspHttpExchange& exchange);

    boot::IEndpoint& endpoint_;
    boot::HttpMethod method_;
    std::string path_;
    core::Size<core::bytes> maxBody_;
    /// Written by the server task, read by the health and confirm tasks.
    /// Relaxed: the flag publishes no other data.
    std::atomic<bool> served_ = false;
    std::array<std::uint8_t, kRequestBodyBlockBytes> block_{};
};

}  // namespace boot_shell
