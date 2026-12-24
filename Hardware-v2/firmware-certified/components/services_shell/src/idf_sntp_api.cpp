// uses-cert: stamp-file GOLD 49C0-7B71-9108-EA6B
/// @file
/// Translation of the SNTP seam onto esp_netif_sntp.

#include "svc_shell/idf_sntp_api.hpp"

#include <cstdint>

#include "esp_netif_sntp.h"
#include "sdkconfig.h"
#include "svc_shell/sntp_delivery.hpp"
#include "svc_shell/sntp_settings.hpp"

#ifndef CONFIG_LWIP_DHCP_GET_NTP_SRV
#error "CONFIG_LWIP_DHCP_GET_NTP_SRV is needed for the server of the DHCP"
#endif

namespace svc_shell {

static_assert(CONFIG_LWIP_DHCP_MAX_NTP_SERVERS <= kNtpDhcpSlots,
              "the DHCP servers must not cover the fixed ones");
static_assert(CONFIG_LWIP_SNTP_MAX_SERVERS >=
                  kNtpDhcpSlots + kNtpFixedServers,
              "the list of the client must hold every server");

static_assert(sizeof(time_t) == sizeof(std::int64_t),
              "the time of the server must not wrap in 2038");

std::atomic<ISntpListener*> IdfSntpApi::listener_{nullptr};

namespace {

// uses-cert: stamp GOLD 27B6-03AD-53FF-ECE2
esp_sntp_config_t configOf(const SntpPlan& plan)
{
    esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG_MULTIPLE(
        kNtpFixedServers,
        ESP_SNTP_SERVER_LIST(plan.fixed.front(), plan.fixed.back()));
    config.server_from_dhcp = plan.serverFromDhcp;
    config.renew_servers_after_new_IP = plan.renewAfterNewAddress;
    config.index_of_first_server = plan.firstFixedIndex;
    return config;
}

}  // namespace

// uses-cert: stamp GOLD DB96-2DE9-4886-DC01
std::expected<void, SntpError> IdfSntpApi::start(
    const SntpSettings& settings, ISntpListener& listener)
{
    listener_.store(&listener);
    if (!settings_) {
        settings_ = settings;
    }
    esp_sntp_config_t config = configOf(sntpPlanOf(*settings_));
    config.sync_cb = &IdfSntpApi::onSync;
    const esp_err_t result = esp_netif_sntp_init(&config);
    // An invalid state means the client was started already.
    if (result != ESP_OK && result != ESP_ERR_INVALID_STATE) {
        return std::unexpected(SntpError::StartFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 38D7-83F8-D49C-B460
void IdfSntpApi::onSync(timeval* time)
{
    if (ISntpListener* listener = listener_.load()) {
        deliverSntpSeconds(time->tv_sec, *listener);
    }
}

}  // namespace svc_shell
