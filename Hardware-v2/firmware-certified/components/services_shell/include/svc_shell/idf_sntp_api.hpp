// uses-cert: stamp-file GOLD 5917-16DE-24C6-7794
/// @file
/// The SNTP client of ESP-IDF. Target only.
#pragma once

#include <sys/time.h>

#include <atomic>
#include <optional>

#include "svc_shell/sntp_api.hpp"

namespace svc_shell {

/// The seam over esp_netif_sntp, in immediate mode: it also sets the system
/// time. The server of the DHCP, when the network gives one, comes before
/// the fixed ones. One object per program, because the callback of ESP-IDF
/// carries no context. Start it only after the network stack started, and
/// before the address is acquired, or the server of the DHCP is ignored.
// uses-cert: stamp GOLD 007B-F168-6B49-40C6
class IdfSntpApi final : public ISntpApi {
public:
    [[nodiscard]] std::expected<void, SntpError> start(
        const SntpSettings& settings, ISntpListener& listener) override;

private:
    /// Called by the lwIP task at every answer of the server.
    static void onSync(timeval* time);

    static std::atomic<ISntpListener*> listener_;
    /// lwIP keeps the pointers to the names: they live as long as the
    /// object.
    std::optional<SntpSettings> settings_;
};

}  // namespace svc_shell
