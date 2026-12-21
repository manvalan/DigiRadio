// uses-cert: stamp-file GOLD 16EC-2323-0448-224D
/// @file
/// Route of a boot endpoint that takes no body: the request is answered by
/// the endpoint's handle(), with an empty body.
#pragma once

#include <string>
#include <string_view>

#include "boot/endpoint.hpp"
#include "boot/http_types.hpp"
#include "boot_shell/esp_http_exchange.hpp"
#include "boot_shell/esp_http_handler.hpp"

namespace boot_shell {

/// Serves one path and method with an endpoint of the boot core, and keeps
/// track of whether a request has been answered.
// uses-cert: stamp GOLD 72AD-6299-776E-1638
class EndpointRoute final : public IEspHttpHandler {
public:
    /// Serves the endpoint on the path and method, which must outlive the
    /// route.
    EndpointRoute(boot::IEndpoint& endpoint, boot::HttpMethod method,
                  std::string_view path);

    /// Answers the request with the endpoint and sends the answer.
    void onRequest(IEspHttpExchange& exchange) override;

    /// True once at least one request has been answered.
    [[nodiscard]] bool served() const noexcept;

private:
    boot::IEndpoint& endpoint_;
    boot::HttpMethod method_;
    std::string path_;
    bool served_ = false;
};

}  // namespace boot_shell
