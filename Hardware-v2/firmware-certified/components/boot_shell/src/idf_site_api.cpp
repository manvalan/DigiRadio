// uses-cert: stamp-file GOLD 3793-8229-10C1-7C84
/// @file
/// ESP-IDF forwarders of the HTTPS client seam.

#include "boot_shell/idf_site_api.hpp"

#include "boot_shell/esp_constants.hpp"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"

namespace boot_shell {

namespace {

/// The handle behind the opaque member.
// uses-cert: stamp GOLD 9C89-9D0E-A73A-274F
esp_http_client_handle_t handleOf(void* client)
{
    return static_cast<esp_http_client_handle_t>(client);
}

/// A client for one verified GET that follows no redirect.
// uses-cert: stamp GOLD DA93-CA40-66D1-9478
esp_http_client_handle_t clientFor(const std::string& url,
                                   core::Delay<core::ms> wait)
{
    esp_http_client_config_t config{};
    config.url = url.c_str();
    config.timeout_ms = static_cast<int>(wait.value());
    config.disable_auto_redirect = true;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    return esp_http_client_init(&config);
}

/// Connects, sends the GET and reads the headers of an initialised client.
// uses-cert: stamp GOLD 6BF8-9D65-5529-823B
EspResult<std::uint16_t> statusAfterHeaders(esp_http_client_handle_t client)
{
    const EspCode code = esp_http_client_open(client, 0);
    if (code != kEspOk) {
        return std::unexpected(code);
    }
    const auto length = esp_http_client_fetch_headers(client);
    if (length < 0) {
        return std::unexpected(static_cast<EspCode>(-length));
    }
    return static_cast<std::uint16_t>(
        esp_http_client_get_status_code(client));
}

}  // namespace

// uses-cert: stamp GOLD C6FD-B903-0FC0-B81C
EspResult<std::uint16_t> IdfSiteApi::open(const std::string& url,
                                          core::Delay<core::ms> wait)
{
    prepare(url, wait);
    if (client_ == nullptr) {
        return std::unexpected(kEspFail);
    }
    return statusAfterHeaders(handleOf(client_));
}

// uses-cert: stamp GOLD 6095-BE28-2F93-CAEB
void IdfSiteApi::prepare(const std::string& url, core::Delay<core::ms> wait)
{
    client_ = clientFor(url, wait);
}

// uses-cert: stamp GOLD F68D-99B3-4A19-5303
EspResult<std::size_t> IdfSiteApi::read(std::span<std::byte> into,
                                        core::Delay<core::ms> wait)
{
    static_cast<void>(esp_http_client_set_timeout_ms(
        handleOf(client_), static_cast<int>(wait.value())));
    const int count = esp_http_client_read(
        handleOf(client_), reinterpret_cast<char*>(into.data()),
        static_cast<int>(into.size()));
    if (count < 0) {
        return std::unexpected(static_cast<EspCode>(-count));
    }
    return static_cast<std::size_t>(count);
}

// uses-cert: stamp GOLD 1E42-116D-BD84-A886
bool IdfSiteApi::isComplete() const
{
    return esp_http_client_is_complete_data_received(handleOf(client_));
}

// uses-cert: stamp GOLD 39A3-C5D0-AF98-F509
void IdfSiteApi::close()
{
    if (client_ != nullptr) {
        static_cast<void>(esp_http_client_cleanup(handleOf(client_)));
        client_ = nullptr;
    }
}

}  // namespace boot_shell
