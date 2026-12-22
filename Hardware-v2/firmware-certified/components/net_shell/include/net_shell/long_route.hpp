// uses-cert: stamp-file GOLD 2FC0-A581-551F-7435
/// @file
/// Route of a long endpoint: refusals are answered at once, the rest is
/// handed to the long worker so that the server task never blocks.
#pragma once

#include <array>
#include <cstdint>

#include "api/long_endpoint.hpp"
#include "api/route_table.hpp"
#include "boot_shell/deferred_exchange.hpp"
#include "boot_shell/esp_http_handler.hpp"
#include "boot_shell/shell_constants.hpp"
#include "net_shell/long_worker.hpp"

namespace net_shell {

/// Serves one table row with a long endpoint.
// uses-cert: stamp GOLD 6BA2-3DF9-E17D-7BC4
class LongRoute final : public boot_shell::IEspHttpHandler {
public:
    /// Serves the endpoint on the row. The endpoint, the worker and the
    /// seam must outlive the route.
    LongRoute(api::ILongEndpoint& endpoint, ILongWorker& worker,
              boot_shell::IDeferringApi& deferring,
              const api::ApiRoute& route) noexcept;

    /// Reads the body and either refuses the request or hands it over.
    void onRequest(boot_shell::IEspHttpExchange& exchange) override;

private:
    void handOver(boot_shell::IEspHttpExchange& exchange,
                  const boot::HttpRequest& request);

    api::ILongEndpoint& endpoint_;
    ILongWorker& worker_;
    boot_shell::IDeferringApi& deferring_;
    api::ApiRoute route_;
    std::array<std::uint8_t, boot_shell::kRequestBodyBlockBytes> block_{};
};

}  // namespace net_shell
