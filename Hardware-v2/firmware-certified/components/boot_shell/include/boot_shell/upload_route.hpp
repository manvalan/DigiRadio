// uses-cert: stamp-file GOLD E120-C7F5-1445-0E32
/// @file
/// Route of the OTA upload: the request body is streamed into the OTA
/// endpoint block by block.
#pragma once

#include <array>
#include <atomic>
#include <cstdint>

#include "boot/http_constants.hpp"
#include "boot/ota_endpoint.hpp"
#include "boot_shell/esp_http_exchange.hpp"
#include "boot_shell/esp_http_handler.hpp"

namespace boot_shell {

/// Serves the upload path. The block storage lives in the route, not on the
/// task stack, because the HTTP server task has little stack.
// uses-cert: stamp GOLD 076D-400D-89BD-F317
class UploadRoute final : public IEspHttpHandler {
public:
    /// Serves the upload through the OTA endpoint, which must outlive the
    /// route.
    explicit UploadRoute(boot::OtaEndpoint& upload) noexcept;

    /// Streams the body into the OTA endpoint and sends its answer.
    void onRequest(IEspHttpExchange& exchange) override;

    /// True once at least one upload has been answered.
    [[nodiscard]] bool served() const noexcept;

private:
    boot::OtaEndpoint& upload_;
    std::array<std::uint8_t, boot::kOtaChunkBytes> chunk_{};
    /// Written by the server task, read by the health and confirm tasks.
    /// Relaxed: the flag publishes no other data.
    std::atomic<bool> served_ = false;
};

}  // namespace boot_shell
