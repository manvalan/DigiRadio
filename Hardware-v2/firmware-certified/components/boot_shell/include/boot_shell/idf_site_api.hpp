// uses-cert: stamp-file GOLD AAD8-704F-4710-4F72
/// @file
/// ESP-IDF implementation of the HTTPS client seam. Compiled for the target
/// only.
#pragma once

#include "boot_shell/esp_site_api.hpp"

namespace boot_shell {

/// Forwards to esp_http_client with the full certificate bundle of ESP-IDF
/// and automatic redirects off.
// uses-cert: stamp GOLD B045-EE92-5CA6-39AC
class IdfSiteApi final : public IEspSiteApi {
public:
    /// Connects, sends the GET and reads the headers; answers the status.
    [[nodiscard]] EspResult<std::uint16_t> open(
        const std::string& url, core::Delay<core::ms> wait) override;

    /// The next bytes of the body.
    [[nodiscard]] EspResult<std::size_t> read(
        std::span<std::byte> into, core::Delay<core::ms> wait) override;

    /// True when the whole announced body has been read.
    [[nodiscard]] bool isComplete() const override;

    /// Frees the client.
    void close() override;

private:
    void prepare(const std::string& url, core::Delay<core::ms> wait);

    /// The esp_http_client handle of the open request.
    void* client_ = nullptr;
};

}  // namespace boot_shell
