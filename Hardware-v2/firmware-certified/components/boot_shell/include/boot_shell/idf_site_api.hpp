// uses-cert: stamp-file GOLD 50B9-02C3-CC7E-4B29
/// @file
/// ESP-IDF implementation of the HTTPS client seam. Compiled for the target
/// only.
#pragma once

#include "boot_shell/esp_site_api.hpp"

namespace boot_shell {

/// Forwards to esp_http_client with the full certificate bundle of ESP-IDF
/// and automatic redirects off.
// uses-cert: stamp GOLD 29D1-71D3-ADF2-AD2E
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
