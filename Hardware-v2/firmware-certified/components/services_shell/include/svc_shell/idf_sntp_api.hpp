// uses-cert: stamp-file GOLD 0245-2632-EE81-BBB4
/// @file
/// The SNTP client of ESP-IDF. Target only.
#pragma once

#include <sys/time.h>

#include <atomic>
#include <string>

#include "svc_shell/sntp_api.hpp"

namespace svc_shell {

/// The seam over esp_netif_sntp, in immediate mode: it also sets the system
/// time. One object per program, because the callback of ESP-IDF carries no
/// context. Start it only after the network stack started.
// uses-cert: stamp GOLD BE08-77A0-F3B6-857E
class IdfSntpApi final : public ISntpApi {
public:
    [[nodiscard]] std::expected<void, SntpError> start(
        const SntpSettings& settings, ISntpListener& listener) override;

private:
    /// Called by the lwIP task at every answer of the server.
    static void onSync(timeval* time);

    static std::atomic<ISntpListener*> listener_;
    /// lwIP keeps the pointer to the name: it lives as long as the object.
    std::string server_;
};

}  // namespace svc_shell
