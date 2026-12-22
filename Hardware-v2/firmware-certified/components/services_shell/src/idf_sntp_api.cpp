// uses-cert: stamp-file GOLD 985C-8563-1764-1F49
/// @file
/// Translation of the SNTP seam onto esp_netif_sntp.

#include "svc_shell/idf_sntp_api.hpp"

#include <cstdint>

#include "esp_netif_sntp.h"
#include "svc_shell/sntp_delivery.hpp"

namespace svc_shell {

static_assert(sizeof(time_t) == sizeof(std::int64_t),
              "the time of the server must not wrap in 2038");

std::atomic<ISntpListener*> IdfSntpApi::listener_{nullptr};

// uses-cert: stamp GOLD 2425-C88C-F62B-969F
std::expected<void, SntpError> IdfSntpApi::start(
    const SntpSettings& settings, ISntpListener& listener)
{
    listener_.store(&listener);
    if (server_.empty()) {
        server_ = settings.server;
    }
    esp_sntp_config_t config =
        ESP_NETIF_SNTP_DEFAULT_CONFIG(server_.c_str());
    config.sync_cb = &IdfSntpApi::onSync;
    const esp_err_t result = esp_netif_sntp_init(&config);
    // An invalid state means the client was started already.
    if (result != ESP_OK && result != ESP_ERR_INVALID_STATE) {
        return std::unexpected(SntpError::StartFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 0522-1E0A-E771-B3AF
void IdfSntpApi::onSync(timeval* time)
{
    if (ISntpListener* listener = listener_.load()) {
        deliverSntpSeconds(time->tv_sec, *listener);
    }
}

}  // namespace svc_shell
