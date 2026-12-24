// uses-cert: stamp-file GOLD 0710-767F-62C6-DC86
/// @file
/// ESP-IDF forwarders of the HTTPS client seam.

#include "boot_shell/idf_site_api.hpp"

#include "boot_shell/esp_constants.hpp"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"

namespace boot_shell {

namespace {

/// The handle behind the opaque member.
// uses-cert: stamp GOLD E903-C3D9-3670-EC6F
esp_http_client_handle_t handleOf(void* client)
{
    return static_cast<esp_http_client_handle_t>(client);
}

/// A client for one verified GET that follows no redirect.
// uses-cert: stamp GOLD 20BF-4D72-6B38-CD80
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
// uses-cert: stamp GOLD 8E83-1B5C-F11F-C2FD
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

// uses-cert: stamp GOLD 3952-781D-A8E4-E5E9
EspResult<std::uint16_t> IdfSiteApi::open(const std::string& url,
                                          core::Delay<core::ms> wait)
{
    prepare(url, wait);
    if (client_ == nullptr) {
        return std::unexpected(kEspFail);
    }
    return statusAfterHeaders(handleOf(client_));
}

// uses-cert: stamp GOLD 64A2-DDC4-9C24-3136
void IdfSiteApi::prepare(const std::string& url, core::Delay<core::ms> wait)
{
    client_ = clientFor(url, wait);
}

// uses-cert: stamp GOLD 40F8-861E-28E6-B35A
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

// uses-cert: stamp GOLD 94C3-5205-B1F3-2B75
bool IdfSiteApi::isComplete() const
{
    return esp_http_client_is_complete_data_received(handleOf(client_));
}

// uses-cert: stamp GOLD 45F6-F5C1-F047-0B45
void IdfSiteApi::close()
{
    if (client_ != nullptr) {
        static_cast<void>(esp_http_client_cleanup(handleOf(client_)));
        client_ = nullptr;
    }
}

}  // namespace boot_shell
