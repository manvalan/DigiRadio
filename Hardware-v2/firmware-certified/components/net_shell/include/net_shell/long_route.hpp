// uses-cert: stamp-file GOLD 10C5-C600-7276-3347
/// @file
/// Route of a long endpoint: refusals are answered at once, the rest is
/// handed to the long worker so that the server task never blocks.
#pragma once

#include <array>
#include <atomic>
#include <cstdint>

#include "api/long_endpoint.hpp"
#include "api/route_table.hpp"
#include "boot/http_types.hpp"
#include "boot_shell/deferred_exchange.hpp"
#include "boot_shell/esp_http_handler.hpp"
#include "boot_shell/shell_constants.hpp"
#include "net_shell/long_worker.hpp"

namespace net_shell {

/// Serves one table row with a long endpoint.
// uses-cert: stamp GOLD 9DAA-25CC-9C9C-CD2D
class LongRoute final : public boot_shell::IEspHttpHandler {
public:
    /// Serves the endpoint on the row. The endpoint, the worker and the
    /// seam must outlive the route.
    LongRoute(api::ILongEndpoint& endpoint, ILongWorker& worker,
              boot_shell::IDeferringApi& deferring,
              const api::ApiRoute& route) noexcept;

    /// Reads the body and either refuses the request or hands it over.
    void onRequest(boot_shell::IEspHttpExchange& exchange) override;

    /// True once at least one request has been answered at once or handed
    /// to the worker, which answers it.
    [[nodiscard]] bool served() const noexcept;

private:
    void answerNow(boot_shell::IEspHttpExchange& exchange,
                   const boot::HttpResponse& response);
    void markServed() noexcept;

    void handOver(boot_shell::IEspHttpExchange& exchange,
                  const boot::HttpRequest& request);

    api::ILongEndpoint& endpoint_;
    ILongWorker& worker_;
    boot_shell::IDeferringApi& deferring_;
    api::ApiRoute route_;
    /// Written by the server task, read by the health and confirm tasks.
    /// Relaxed: the flag publishes no other data.
    std::atomic<bool> served_ = false;
    std::array<std::uint8_t, boot_shell::kRequestBodyBlockBytes> block_{};
};

}  // namespace net_shell
